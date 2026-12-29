#include "gt4sr/d3d11_context_state_guard.hpp"

namespace gt4sr::radar
{
    namespace
    {
        template <typename T>
        void Release(T*& value) noexcept
        {
            if (value != nullptr)
            {
                value->Release();
                value = nullptr;
            }
        }
    }

    D3D11ContextStateGuard::~D3D11ContextStateGuard()
    {
        Reset();
    }

    bool D3D11ContextStateGuard::Initialize(
        ID3D11Device* device,
        ID3D11DeviceContext* context) noexcept
    {
        Reset();
        if (device == nullptr || context == nullptr ||
            context->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE)
        {
            return false;
        }

        ID3D11Device* contextDevice = nullptr;
        context->GetDevice(&contextDevice);
        const bool sameDevice = contextDevice == device;
        Release(contextDevice);
        if (!sameDevice)
        {
            return false;
        }

        if (FAILED(device->QueryInterface(
            __uuidof(ID3D11Device1), reinterpret_cast<void**>(&device_))) ||
            FAILED(context->QueryInterface(
                __uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&context_))))
        {
            Reset();
            return false;
        }

        const D3D_FEATURE_LEVEL featureLevel = device->GetFeatureLevel();
        D3D_FEATURE_LEVEL chosenFeatureLevel{};
        const UINT contextStateFlags =
            (device->GetCreationFlags() & D3D11_CREATE_DEVICE_SINGLETHREADED) != 0
                ? D3D11_1_CREATE_DEVICE_CONTEXT_STATE_SINGLETHREADED
                : 0;
        if (FAILED(device_->CreateDeviceContextState(
            contextStateFlags,
            &featureLevel,
            1,
            D3D11_SDK_VERSION,
            __uuidof(ID3D11Device1),
            &chosenFeatureLevel,
            &privateState_)) ||
            privateState_ == nullptr ||
            chosenFeatureLevel != featureLevel)
        {
            Reset();
            return false;
        }

        return true;
    }

    bool D3D11ContextStateGuard::Begin() noexcept
    {
        if (context_ == nullptr || privateState_ == nullptr || active_)
        {
            return false;
        }

        previousState_ = nullptr;
        context_->SwapDeviceContextState(privateState_, &previousState_);
        if (previousState_ == nullptr)
        {
            return false;
        }

        active_ = true;
        return true;
    }

    bool D3D11ContextStateGuard::End() noexcept
    {
        if (!active_ || context_ == nullptr || previousState_ == nullptr)
        {
            return false;
        }

        ID3DDeviceContextState* activatedState = nullptr;
        context_->SwapDeviceContextState(previousState_, &activatedState);
        active_ = false;
        Release(previousState_);
        Release(activatedState);
        return true;
    }

    void D3D11ContextStateGuard::Reset() noexcept
    {
        if (active_)
        {
            End();
        }

        Release(previousState_);
        Release(privateState_);
        Release(context_);
        Release(device_);
        active_ = false;
    }
}
