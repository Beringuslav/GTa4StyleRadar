#pragma once

#include <d3d11_1.h>

namespace gt4sr::radar
{
    // Saves and restores the immediate D3D11 context state using the D3D11.1
    // context-state object API. Begin and End must run on the context's owner thread.
    class D3D11ContextStateGuard
    {
    public:
        D3D11ContextStateGuard() noexcept = default;
        ~D3D11ContextStateGuard();

        D3D11ContextStateGuard(const D3D11ContextStateGuard&) = delete;
        D3D11ContextStateGuard& operator=(const D3D11ContextStateGuard&) = delete;

        bool Initialize(ID3D11Device* device, ID3D11DeviceContext* context) noexcept;
        bool Begin() noexcept;
        bool End() noexcept;
        void Reset() noexcept;
        bool IsActive() const noexcept { return active_; }

    private:
        ID3D11Device1* device_ = nullptr;
        ID3D11DeviceContext1* context_ = nullptr;
        ID3DDeviceContextState* privateState_ = nullptr;
        ID3DDeviceContextState* previousState_ = nullptr;
        bool active_ = false;
    };
}
