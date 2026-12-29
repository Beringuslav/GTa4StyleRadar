#pragma once
#include <d3d11.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include "gt4sr/meter_pixel_sampler.hpp"
namespace gt4sr::radar {
struct D3D11ReadbackResult {
    std::size_t width = 0, height = 0, rowPitchBytes = 0;
    std::uint64_t frameId = 0;
    PixelChannelOrder channelOrder = PixelChannelOrder::Rgba;
};
class D3D11PixelReadback {
public:
    D3D11PixelReadback() noexcept = default;
    ~D3D11PixelReadback();
    D3D11PixelReadback(const D3D11PixelReadback&) = delete;
    D3D11PixelReadback& operator=(const D3D11PixelReadback&) = delete;
    bool Queue(ID3D11Device*, ID3D11DeviceContext*, ID3D11Texture2D*,
        const D3D11_BOX&, std::uint64_t frameId) noexcept;
    bool TryReadback(ID3D11DeviceContext*, std::uint8_t* destination,
        std::size_t destinationRowPitchBytes, std::size_t destinationBufferSize,
        D3D11ReadbackResult& result) noexcept;
    void Reset() noexcept;
private:
    static constexpr std::size_t kSlotCount = 3;
    struct Slot {
        ID3D11Texture2D* staging = nullptr;
        ID3D11Query* completion = nullptr;
        bool pending = false;
        std::uint64_t frameId = 0;
    };
    bool EnsureResources(ID3D11Device*, const D3D11_TEXTURE2D_DESC&,
        std::size_t cropWidth, std::size_t cropHeight) noexcept;
    void ReleaseTextureResources() noexcept;
    ID3D11Device* device_ = nullptr;
    ID3D11Texture2D* resolveTexture_ = nullptr;
    std::array<Slot, kSlotCount> slots_{};
    UINT sourceWidth_ = 0, sourceHeight_ = 0, sampleCount_ = 0;
    DXGI_FORMAT format_ = DXGI_FORMAT_UNKNOWN;
    std::size_t cropWidth_ = 0, cropHeight_ = 0, nextSlot_ = 0;
    PixelChannelOrder channelOrder_ = PixelChannelOrder::Rgba;
};
}
