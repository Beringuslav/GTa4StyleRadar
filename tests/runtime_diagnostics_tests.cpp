#include "gt4sr/runtime_diagnostics.hpp"
#include "gt4sr/scripthookv_runtime_probe.hpp"
#include "gt4sr/radar_overlay_runtime.hpp"
#include "gt4sr/radar_overlay_visibility.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <array>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace
{
    int failures = 0;
    gt4sr::runtime::ScriptHookVApi::PresentCallback g_presentCallback = nullptr;

    void MockPresentCallbackRegister(
        gt4sr::runtime::ScriptHookVApi::PresentCallback callback)
    {
        g_presentCallback = callback;
    }

    void MockPresentCallbackUnregister(
        gt4sr::runtime::ScriptHookVApi::PresentCallback callback)
    {
        if (g_presentCallback == callback)
        {
            g_presentCallback = nullptr;
        }
    }

    void Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    }

    std::wstring GetLogPath(HMODULE module)
    {
        std::array<wchar_t, 32768> buffer{};
        const DWORD length = GetModuleFileNameW(
            module,
            buffer.data(),
            static_cast<DWORD>(buffer.size()));
        if (length == 0 || length >= buffer.size())
        {
            return {};
        }

        std::wstring path(buffer.data(), length);
        const std::size_t separator = path.find_last_of(L"\\/");
        if (separator == std::wstring::npos)
        {
            return {};
        }

        path.resize(separator + 1);
        path += L"GTa4StyleRadar.log";
        return path;
    }
}

int main()
{
    using gt4sr::runtime::IsOverlayStateFresh;
    Check(IsOverlayStateFresh(1000, 900, 250), "recent script state is fresh");
    Check(!IsOverlayStateFresh(1200, 900, 250), "stale script state suppresses Present overlay");
    Check(!IsOverlayStateFresh(900, 1000, 250), "clock reversal fails closed");
    Check(!IsOverlayStateFresh(1000, 0, 250), "missing script snapshot fails closed");
    Check(!gt4sr::runtime::IsRendererInitializationRetryDue(999, 1000),
        "renderer initialization retry waits until its scheduled retry time");
    Check(gt4sr::runtime::IsRendererInitializationRetryDue(1000, 1000),
        "renderer initialization retry becomes due at its scheduled time");
    const auto initialRadarStatus=gt4sr::runtime::GetRadarOverlayAssetStatus();
    Check(!initialRadarStatus.rendererInitializationAttempted &&
        !initialRadarStatus.rendererInitialized &&
        !initialRadarStatus.ringGeometryValid &&
        !initialRadarStatus.renderPlanValid &&
        !initialRadarStatus.renderAttempted &&
        !initialRadarStatus.renderSucceeded,
        "renderer diagnostics start unverified before the first Present draw");

    gt4sr::runtime::FileVersion kernelVersion{};
    const auto kernelStatus = gt4sr::runtime::ProbeLoadedModuleFileVersion(
        L"kernel32.dll", kernelVersion);
    Check(kernelStatus == gt4sr::runtime::ModuleProbeStatus::VersionAvailable,
        "loaded Windows system module exposes a readable file version");
    Check(kernelVersion.major != 0,
        "loaded Windows system module version has a nonzero major component");

    gt4sr::runtime::FileVersion missingVersion{};
    const auto missingStatus = gt4sr::runtime::ProbeLoadedModuleFileVersion(
        L"GTa4StyleRadar_Missing_Module_Test.dll", missingVersion);
    Check(missingStatus == gt4sr::runtime::ModuleProbeStatus::NotLoaded,
        "missing module is reported as not loaded");

    gt4sr::runtime::FileVersion invalidVersion{};
    const auto invalidStatus = gt4sr::runtime::ProbeLoadedModuleFileVersion(
        nullptr, invalidVersion);
    Check(invalidStatus == gt4sr::runtime::ModuleProbeStatus::InvalidArgument,
        "null module name is rejected");

    HMODULE module = GetModuleHandleW(nullptr);
    Check(module != nullptr, "test executable module handle is available");

    if (module != nullptr)
    {
        const std::wstring logPath = GetLogPath(module);
        Check(!logPath.empty(), "test executable log path is resolved");

        DeleteFileW(logPath.c_str());
        gt4sr::runtime::RuntimeDiagnosticsThread(module);

        const DWORD attributes = GetFileAttributesW(logPath.c_str());
        Check(attributes != INVALID_FILE_ATTRIBUTES,
            "runtime diagnostics worker creates its log file");

        if (attributes != INVALID_FILE_ATTRIBUTES)
        {
            HANDLE file = CreateFileW(
                logPath.c_str(),
                GENERIC_READ,
                FILE_SHARE_READ | FILE_SHARE_WRITE,
                nullptr,
                OPEN_EXISTING,
                FILE_ATTRIBUTE_NORMAL,
                nullptr);

            Check(file != INVALID_HANDLE_VALUE,
                "runtime diagnostics log can be opened");

            if (file != INVALID_HANDLE_VALUE)
            {
                LARGE_INTEGER fileSize{};
                Check(GetFileSizeEx(file, &fileSize) != 0 && fileSize.QuadPart > 0,
                    "runtime diagnostics log is non-empty");

                if (fileSize.QuadPart > 0 && fileSize.QuadPart < 1024 * 1024)
                {
                    std::string contents(static_cast<std::size_t>(fileSize.QuadPart), '\0');
                    DWORD bytesRead = 0;
                    Check(ReadFile(file, contents.data(),
                        static_cast<DWORD>(contents.size()), &bytesRead, nullptr) != 0,
                        "runtime diagnostics log can be read");
                    contents.resize(bytesRead);
                    Check(contents.find("[GTa4StyleRadar] runtime diagnostics start") !=
                        std::string::npos,
                        "runtime diagnostics startup marker is written");
                    Check(contents.find("runtime_module_pin=success") !=
                        std::string::npos,
                        "runtime module is pinned before any external callback registration");
                    Check(contents.find("\\r\\n") == std::string::npos,
                        "diagnostics uses real line endings instead of escaped text");
                    Check(contents.find("scripthookv_module=") != std::string::npos,
                        "diagnostics records the point-in-time Script Hook V module probe");
                    Check(contents.find("scripthookv_script_register_call_completed=0") != std::string::npos,
                        "diagnostics does not claim Script Hook V registration without the module");
                    Check(contents.find("present_callback_registration_requested=0") != std::string::npos,
                        "diagnostics records that no Present callback registration was requested");
                    Check(contents.find("present_callback_invoked=0") != std::string::npos,
                        "diagnostics does not claim that a Present callback ran");
                    Check(contents.find("runtime_overlay=callback_unavailable") != std::string::npos,
                        "diagnostics reports that the runtime overlay callback is unavailable");
                    Check(contents.find("radardisc_asset=found") != std::string::npos,
                        "diagnostics finds the packaged front radar artwork");
                    Check(contents.find("radardisc_texture=loaded") != std::string::npos,
                        "diagnostics loads the packaged front radar artwork");
                    Check(contents.find("radarringback_asset=found") != std::string::npos,
                        "diagnostics finds the packaged backing radar artwork");
                    Check(contents.find("radarringback_texture=loaded") != std::string::npos,
                        "diagnostics loads the packaged backing radar artwork");
                }

                CloseHandle(file);
            }
        }

        DeleteFileW(logPath.c_str());
    }

    gt4sr::runtime::ScriptHookVApi callbackApi{};
    callbackApi.presentCallbackRegister = &MockPresentCallbackRegister;
    callbackApi.presentCallbackUnregister = &MockPresentCallbackUnregister;
    Check(gt4sr::runtime::RegisterRadarOverlayCallback(callbackApi),
        "Present callback registration request succeeds when both optional exports exist");
    Check(gt4sr::runtime::IsRadarOverlayCallbackRegistrationRequested(),
        "Present callback registration request is tracked separately");
    Check(!gt4sr::runtime::WasRadarOverlayCallbackInvoked(),
        "registration request alone does not claim callback invocation");
    if (g_presentCallback != nullptr)
    {
        g_presentCallback(nullptr);
    }
    Check(gt4sr::runtime::WasRadarOverlayCallbackInvoked(),
        "callback invocation is observed independently of registration");
    gt4sr::runtime::UnregisterRadarOverlayCallback(callbackApi);
    Check(!gt4sr::runtime::IsRadarOverlayCallbackRegistrationRequested(),
        "Present callback registration request is cleared on unregister");

    if (failures != 0)
    {
        std::cerr << failures << " runtime diagnostics test(s) failed.\n";
        return 1;
    }

    std::cout << "All runtime diagnostics tests passed.\n";
    return 0;
}
