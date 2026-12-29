#include "gt4sr/d3d11_pixel_readback.hpp"
#include <algorithm>
#include <cstring>
#include <limits>
namespace gt4sr::radar {
namespace {
template <typename T> void ReleaseCom(T*& value) noexcept {
    if (value) { value->Release(); value = nullptr; }
}
bool ChannelOrderFor(DXGI_FORMAT format, PixelChannelOrder& order) noexcept {
    switch (format) {
    case DXGI_FORMAT_R8G8B8A8_UNORM:
    case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: order = PixelChannelOrder::Rgba; return true;
    case DXGI_FORMAT_B8G8R8A8_UNORM:
    case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: order = PixelChannelOrder::Bgra; return true;
    default: return false;
    }
}
bool SameDevice(ID3D11Device* expected, ID3D11DeviceChild* object) noexcept {
    if (!expected || !object) return false;
    ID3D11Device* actual = nullptr;
    object->GetDevice(&actual);
    const bool same = actual == expected;
    ReleaseCom(actual);
    return same;
}
}
D3D11PixelReadback::~D3D11PixelReadback() { Reset(); }

bool D3D11PixelReadback::Queue(ID3D11Device* device, ID3D11DeviceContext* context,
    ID3D11Texture2D* source, const D3D11_BOX& box, std::uint64_t frameId) noexcept {
    if (!device || !context || !source || !SameDevice(device, source) || !SameDevice(device, context))
        return false;
    D3D11_TEXTURE2D_DESC desc{};
    source->GetDesc(&desc);
    PixelChannelOrder order{};
    if (!ChannelOrderFor(desc.Format, order) || desc.Width == 0 || desc.Height == 0 ||
        desc.SampleDesc.Count == 0 || box.left >= box.right || box.top >= box.bottom ||
        box.front != 0 || box.back != 1 || box.right > desc.Width || box.bottom > desc.Height)
        return false;
    const std::size_t width = box.right - box.left;
    const std::size_t height = box.bottom - box.top;
    if (!EnsureResources(device, desc, width, height)) return false;

    std::size_t chosen = kSlotCount;
    for (std::size_t n = 0; n < kSlotCount; ++n) {
        const std::size_t i = (nextSlot_ + n) % kSlotCount;
        if (!slots_[i].pending) { chosen = i; break; }
    }
    if (chosen == kSlotCount) return false;

    ID3D11Texture2D* copySource = source;
    if (desc.SampleDesc.Count > 1) {
        if (!resolveTexture_) return false;
        context->ResolveSubresource(resolveTexture_, 0, source, 0, desc.Format);
        copySource = resolveTexture_;
    }
    Slot& slot = slots_[chosen];
    context->CopySubresourceRegion(slot.staging, 0, 0, 0, 0, copySource, 0, &box);
    context->End(slot.completion);
    slot.pending = true;
    slot.frameId = frameId;
    nextSlot_ = (chosen + 1) % kSlotCount;
    channelOrder_ = order;
    return true;
}

bool D3D11PixelReadback::TryReadback(ID3D11DeviceContext* context,
    std::uint8_t* destination, std::size_t destinationPitch,
    std::size_t destinationSize, D3D11ReadbackResult& result) noexcept {
    result = {};
    if (!context || !device_ || !SameDevice(device_, context) || !destination ||
        cropWidth_ == 0 || cropHeight_ == 0 ||
        cropWidth_ > std::numeric_limits<std::size_t>::max() / 4)
        return false;
    const std::size_t rowBytes = cropWidth_ * 4;
    if (destinationPitch < rowBytes || destinationPitch == 0 ||
        cropHeight_ > std::numeric_limits<std::size_t>::max() / destinationPitch ||
        destinationSize < destinationPitch * cropHeight_)
        return false;

    std::size_t chosen = kSlotCount;
    std::uint64_t oldest = std::numeric_limits<std::uint64_t>::max();
    for (std::size_t i = 0; i < kSlotCount; ++i) {
        if (slots_[i].pending && slots_[i].frameId < oldest) {
            oldest = slots_[i].frameId;
            chosen = i;
        }
    }
    if (chosen == kSlotCount) return false;
    Slot& slot = slots_[chosen];
    BOOL complete = FALSE;
    const HRESULT queryHr = context->GetData(slot.completion, &complete, sizeof(complete),
        D3D11_ASYNC_GETDATA_DONOTFLUSH);
    if (queryHr == S_FALSE || (SUCCEEDED(queryHr) && complete == FALSE)) return false;
    if (FAILED(queryHr)) { slot.pending = false; return false; }

    D3D11_MAPPED_SUBRESOURCE mapped{};
    const HRESULT mapHr = context->Map(slot.staging, 0, D3D11_MAP_READ, 0, &mapped);
    if (FAILED(mapHr)) { slot.pending = false; return false; }
    if (!mapped.pData || mapped.RowPitch < rowBytes) {
        context->Unmap(slot.staging, 0);
        slot.pending = false;
        return false;
    }
    const auto* src = static_cast<const std::uint8_t*>(mapped.pData);
    for (std::size_t y = 0; y < cropHeight_; ++y)
        std::memcpy(destination + y * destinationPitch, src + y * mapped.RowPitch, rowBytes);
    context->Unmap(slot.staging, 0);

    result.width = cropWidth_;
    result.height = cropHeight_;
    result.rowPitchBytes = destinationPitch;
    result.frameId = slot.frameId;
    result.channelOrder = channelOrder_;
    slot.pending = false;
    return true;
}

bool D3D11PixelReadback::EnsureResources(ID3D11Device* device,
    const D3D11_TEXTURE2D_DESC& desc, std::size_t width, std::size_t height) noexcept {
    if (device_ != device) {
        Reset();
        device_ = device;
        device_->AddRef();
    }
    const bool same = sourceWidth_ == desc.Width && sourceHeight_ == desc.Height &&
        sampleCount_ == desc.SampleDesc.Count && format_ == desc.Format &&
        cropWidth_ == width && cropHeight_ == height &&
        std::all_of(slots_.begin(), slots_.end(), [](const Slot& s) {
            return s.staging && s.completion;
        });
    if (same) return true;
    ReleaseTextureResources();
    if (width == 0 || height == 0 ||
        width > std::numeric_limits<UINT>::max() ||
        height > std::numeric_limits<UINT>::max())
        return false;

    if (desc.SampleDesc.Count > 1) {
        UINT support = 0;
        if (FAILED(device->CheckFormatSupport(desc.Format, &support)) ||
            (support & D3D11_FORMAT_SUPPORT_MULTISAMPLE_RESOLVE) == 0)
            return false;
        D3D11_TEXTURE2D_DESC resolveDesc{};
        resolveDesc.Width = desc.Width;
        resolveDesc.Height = desc.Height;
        resolveDesc.MipLevels = 1;
        resolveDesc.ArraySize = 1;
        resolveDesc.Format = desc.Format;
        resolveDesc.SampleDesc.Count = 1;
        resolveDesc.Usage = D3D11_USAGE_DEFAULT;
        resolveDesc.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (FAILED(device->CreateTexture2D(&resolveDesc, nullptr, &resolveTexture_))) {
            ReleaseTextureResources();
            return false;
        }
    }

    D3D11_TEXTURE2D_DESC stagingDesc{};
    stagingDesc.Width = static_cast<UINT>(width);
    stagingDesc.Height = static_cast<UINT>(height);
    stagingDesc.MipLevels = 1;
    stagingDesc.ArraySize = 1;
    stagingDesc.Format = desc.Format;
    stagingDesc.SampleDesc.Count = 1;
    stagingDesc.Usage = D3D11_USAGE_STAGING;
    stagingDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    D3D11_QUERY_DESC queryDesc{};
    queryDesc.Query = D3D11_QUERY_EVENT;
    for (Slot& slot : slots_) {
        if (FAILED(device->CreateTexture2D(&stagingDesc, nullptr, &slot.staging)) ||
            FAILED(device->CreateQuery(&queryDesc, &slot.completion))) {
            ReleaseTextureResources();
            return false;
        }
    }
    sourceWidth_ = desc.Width;
    sourceHeight_ = desc.Height;
    sampleCount_ = desc.SampleDesc.Count;
    format_ = desc.Format;
    cropWidth_ = width;
    cropHeight_ = height;
    nextSlot_ = 0;
    return true;
}

void D3D11PixelReadback::ReleaseTextureResources() noexcept {
    for (Slot& slot : slots_) {
        ReleaseCom(slot.staging);
        ReleaseCom(slot.completion);
        slot.pending = false;
        slot.frameId = 0;
    }
    ReleaseCom(resolveTexture_);
    sourceWidth_ = sourceHeight_ = sampleCount_ = 0;
    format_ = DXGI_FORMAT_UNKNOWN;
    cropWidth_ = cropHeight_ = nextSlot_ = 0;
}
void D3D11PixelReadback::Reset() noexcept {
    ReleaseTextureResources();
    ReleaseCom(device_);
    channelOrder_ = PixelChannelOrder::Rgba;
}
}
