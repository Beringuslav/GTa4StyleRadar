#include "gt4sr/runtime_diagnostics.hpp"

#include "gt4sr/build_identity.hpp"
#include "gt4sr/radar_asset_paths.hpp"
#include "gt4sr/radar_texture_asset.hpp"
#include "gt4sr/radar_overlay_runtime.hpp"
#include "gt4sr/scripthookv_runtime_probe.hpp"
#include "gt4sr/scaleform_runtime_probe.hpp"

#include <cstdint>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#pragma comment(lib, "Version.lib")

namespace
{
    std::mutex g_logMutex;

    std::wstring GetModulePath(HMODULE module)
    {
        std::vector<wchar_t> buffer(512);
        constexpr std::size_t maxCharacters = 32768;

        while (buffer.size() <= maxCharacters)
        {
            const DWORD length = GetModuleFileNameW(
                module,
                buffer.data(),
                static_cast<DWORD>(buffer.size()));

            if (length == 0)
            {
                return {};
            }

            if (length < buffer.size())
            {
                return std::wstring(buffer.data(), length);
            }

            if (buffer.size() == maxCharacters)
            {
                break;
            }

            buffer.resize((buffer.size() * 2 > maxCharacters)
                ? maxCharacters
                : buffer.size() * 2);
        }

        return {};
    }

    std::wstring BuildLogPath(HMODULE module)
    {
        std::wstring path = GetModulePath(module);
        if (path.empty())
        {
            return {};
        }

        const std::size_t separator = path.find_last_of(L"\\/");
        if (separator == std::wstring::npos)
        {
            return {};
        }

        path.resize(separator + 1);
        path += L"GTa4StyleRadar.log";
        return path;
    }

    std::wstring BuildIniPath(HMODULE module)
    {
        std::wstring path = GetModulePath(module);
        if (path.empty())
        {
            return {};
        }

        const std::size_t separator = path.find_last_of(L"\\/");
        if (separator == std::wstring::npos)
        {
            return {};
        }

        path.resize(separator + 1);
        path += L"GTa4StyleRadar.ini";
        return path;
    }

    bool PinModuleForProcessLifetime(HMODULE module) noexcept
    {
        if (module == nullptr)
        {
            return false;
        }

        HMODULE pinnedModule = nullptr;
        return GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                GET_MODULE_HANDLE_EX_FLAG_PIN,
            reinterpret_cast<LPCWSTR>(module),
            &pinnedModule) != FALSE;
    }

    void WriteLog(HMODULE module, const std::string& message)
    {
        std::lock_guard<std::mutex> lock(g_logMutex);
        const std::wstring path = BuildLogPath(module);
        if (path.empty())
        {
            OutputDebugStringA(message.c_str());
            return;
        }

        HANDLE file = CreateFileW(
            path.c_str(),
            FILE_APPEND_DATA,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr,
            OPEN_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,
            nullptr);

        if (file == INVALID_HANDLE_VALUE)
        {
            OutputDebugStringA(message.c_str());
            return;
        }

        DWORD written = 0;
        WriteFile(
            file,
            message.data(),
            static_cast<DWORD>(message.size()),
            &written,
            nullptr);
        CloseHandle(file);
    }

    bool ReadMainModuleFileVersion(VS_FIXEDFILEINFO& versionInfo)
    {
        const std::wstring executablePath = GetModulePath(nullptr);
        if (executablePath.empty())
        {
            return false;
        }

        DWORD ignored = 0;
        const DWORD versionInfoSize = GetFileVersionInfoSizeW(
            executablePath.c_str(), &ignored);
        if (versionInfoSize == 0)
        {
            return false;
        }

        std::vector<std::uint8_t> versionData(versionInfoSize);
        if (GetFileVersionInfoW(
            executablePath.c_str(), 0, versionInfoSize, versionData.data()) == 0)
        {
            return false;
        }

        VS_FIXEDFILEINFO* fixedInfo = nullptr;
        UINT fixedInfoSize = 0;
        if (VerQueryValueW(
            versionData.data(), L"\\",
            reinterpret_cast<void**>(&fixedInfo), &fixedInfoSize) == 0 ||
            fixedInfo == nullptr ||
            fixedInfoSize < sizeof(VS_FIXEDFILEINFO) ||
            fixedInfo->dwSignature != 0xFEEF04BD)
        {
            return false;
        }

        versionInfo = *fixedInfo;
        return true;
    }

    std::string FormatFileVersion(const VS_FIXEDFILEINFO& versionInfo)
    {
        std::ostringstream output;
        output << "main_file_version="
            << HIWORD(versionInfo.dwFileVersionMS) << '.'
            << LOWORD(versionInfo.dwFileVersionMS) << '.'
            << HIWORD(versionInfo.dwFileVersionLS) << '.'
            << LOWORD(versionInfo.dwFileVersionLS) << "\r\n";
        return output.str();
    }

    std::string FormatIdentity(const gt4sr::runtime::PeImageIdentity& identity)
    {
        std::ostringstream output;
        output << "main_pe_machine=0x" << std::hex << std::uppercase
            << identity.machine
            << " optional_magic=0x" << identity.optionalHeaderMagic
            << " timestamp=0x" << identity.timeDateStamp
            << " image_size=0x" << identity.sizeOfImage
            << "\r\n";
        return output.str();
    }

}

namespace gt4sr::runtime
{
    void AppendRuntimeLog(HMODULE module, const std::string& message)
    {
        WriteLog(module, message);
    }

    DWORD WINAPI RuntimeDiagnosticsThread(LPVOID moduleParameter)
    {
        HMODULE self = static_cast<HMODULE>(moduleParameter);
        if (self == nullptr)
        {
            SetScaleformProbeEnabled(false);
            return 0;
        }

        // Pin before registering callbacks so no callback can outlive this
        // module if an ASI loader attempts to unload it.
        if (!PinModuleForProcessLifetime(self))
        {
            WriteLog(self, "[GTa4StyleRadar] runtime_module_pin=failed; runtime remains inactive; no callbacks registered\r\n");
            SetScaleformProbeEnabled(false);
            return 0;
        }
        WriteLog(self, "[GTa4StyleRadar] runtime_module_pin=success; explicit_unload=unsupported\r\n");

        // Register only after DllMain has returned, outside the loader lock.
        // Wait briefly for Script Hook V because load order is not guaranteed.
        for (unsigned attempt = 0;
             attempt < 300 && GetModuleHandleW(L"ScriptHookV.dll") == nullptr;
             ++attempt)
        {
            Sleep(100);
        }
        const bool scriptRegistered = RegisterScaleformProbe(self);
        if (!scriptRegistered)
        {
            WriteLog(self, "[GTa4StyleRadar] scripthookv_registration=unavailable; runtime remains inactive\r\n");
        }

        std::ostringstream log;
        log << "\r\n[GTa4StyleRadar] runtime diagnostics start\r\n";

        PeImageIdentity identity{};
        if (!ReadMainModuleIdentity(identity))
        {
            log << "main_pe_identity=unavailable_or_not_x64\r\n";
            log << "runtime_hooks=disabled\r\n";
            SetScaleformProbeEnabled(false);
            WriteLog(self, log.str());
            return 0;
        }

        log << FormatIdentity(identity);

        VS_FIXEDFILEINFO fileVersion{};
        const bool gameVersionAvailable = ReadMainModuleFileVersion(fileVersion);
        if (gameVersionAvailable)
        {
            log << FormatFileVersion(fileVersion);
        }
        else
        {
            log << "main_file_version=unavailable\r\n";
        }

        FileVersion scriptHookVersion{};
        const ModuleProbeStatus scriptHookStatus =
            ProbeLoadedModuleFileVersion(L"ScriptHookV.dll", scriptHookVersion);
        switch (scriptHookStatus)
        {
        case ModuleProbeStatus::NotLoaded:
            log << "scripthookv_module=not_loaded_at_probe\r\n";
            break;
        case ModuleProbeStatus::VersionUnavailable:
            log << "scripthookv_module=loaded\r\n";
            log << "scripthookv_file_version=unavailable\r\n";
            break;
        case ModuleProbeStatus::VersionAvailable:
            log << "scripthookv_module=loaded\r\n";
            log << "scripthookv_file_version="
                << scriptHookVersion.major << '.'
                << scriptHookVersion.minor << '.'
                << scriptHookVersion.build << '.'
                << scriptHookVersion.revision << "\r\n";
            break;
        case ModuleProbeStatus::InvalidArgument:
            log << "scripthookv_module_probe=invalid_argument\r\n";
            break;
        }

        const std::wstring iniPath = BuildIniPath(self);
        const bool waveEffectEnabled = iniPath.empty() ||
            GetPrivateProfileIntW(L"Radar", L"EnableWaveEffect", 1, iniPath.c_str()) != 0;
        SetRadarWaveEffectEnabled(waveEffectEnabled);
        log << "radar_wave_effect=" << (waveEffectEnabled ? "enabled" : "disabled") << "\r\n";

        // Game and Script Hook V file versions are diagnostic metadata only.
        // Never block the runtime probe because a version pair is unknown.
        log << "compatibility_policy=version_agnostic_runtime_detection\r\n";
        log << "compatibility_profile=not_version_gated\r\n";

        // Decode the alpha mask before enabling the script thread. This keeps
        // the Present callback from drawing an unmasked ring on its first frame.
        std::wstring radardiscPath;
        const bool radardiscFound =
            gt4sr::assets::ResolveRadardiscPath(self, radardiscPath);
        gt4sr::assets::Rgba8Image radardiscImage;
        const bool radardiscTextureLoaded =
            radardiscFound && gt4sr::assets::LoadPngRgba8(
                radardiscPath, radardiscImage);
        if (radardiscTextureLoaded)
        {
            SetRadarOverlayMaskImage(std::move(radardiscImage), true);
        }
        else
        {
            // Fail closed: without the authored disc texture the runtime
            // must not render unmasked fill or divider geometry.
            SetRadarOverlayMaskImage(gt4sr::assets::Rgba8Image{}, false);
        }

        std::wstring radarringbackPath;
        const bool radarringbackFound=gt4sr::assets::ResolveRadarringbackPath(self,radarringbackPath);
        gt4sr::assets::Rgba8Image radarringbackImage;
        const bool radarringbackTextureLoaded=radarringbackFound &&
            gt4sr::assets::LoadPngRgba8(radarringbackPath,radarringbackImage,false);
        SetRadarOverlayBackingImage(radarringbackTextureLoaded?std::move(radarringbackImage):gt4sr::assets::Rgba8Image{});

        const RadarOverlayAssetStatus radardiscMaskStatus =
            GetRadarOverlayAssetStatus();
        log << "radardisc_alpha_mask="
            << (radardiscMaskStatus.alphaMaskUsable ? "usable" : "unusable") << "\r\n";
        log << "radardisc_alpha_ring_geometry="
            << (radardiscMaskStatus.alphaRingGeometryMeasured ? "measured" : "unavailable") << "\r\n";
        log << "radardisc_alpha_ring_inner_radius_ratio="
            << std::fixed << std::setprecision(4) << radardiscMaskStatus.innerRadiusRatio << "\r\n";
        log << "radardisc_alpha_ring_outer_radius_ratio="
            << std::fixed << std::setprecision(4) << radardiscMaskStatus.outerRadiusRatio << "\r\n";
        log << "radar_renderer_init_attempted="
            << (radardiscMaskStatus.rendererInitializationAttempted ? 1 : 0) << "\r\n";
        log << "radar_renderer_initialized="
            << (radardiscMaskStatus.rendererInitialized ? 1 : 0) << "\r\n";
        log << "radar_ring_geometry_valid="
            << (radardiscMaskStatus.ringGeometryValid ? 1 : 0) << "\r\n";
        log << "radar_render_attempted="
            << (radardiscMaskStatus.renderAttempted ? 1 : 0) << "\r\n";
        log << "radar_render_success="
            << (radardiscMaskStatus.renderSucceeded ? 1 : 0) << "\r\n";

        log << "radardisc_asset="
            << (radardiscFound ? "found" : "missing_or_unreadable") << "\r\n";
        log << "radardisc_texture="
            << (radardiscTextureLoaded ? "loaded" : "disabled_missing_or_invalid")
            << "\r\n";
        log << "radarringback_asset=" << (radarringbackFound ? "found" : "optional_missing") << "\r\n";
        log << "radarringback_texture=" << (radarringbackTextureLoaded ? "loaded" : "not_loaded") << "\r\n";
        if (!radardiscPath.empty())
        {
            const int utf8Length = WideCharToMultiByte(
                CP_UTF8, 0, radardiscPath.data(),
                static_cast<int>(radardiscPath.size()),
                nullptr, 0, nullptr, nullptr);
            if (utf8Length > 0)
            {
                std::string utf8Path(static_cast<std::size_t>(utf8Length), '\0');
                WideCharToMultiByte(
                    CP_UTF8, 0, radardiscPath.data(),
                    static_cast<int>(radardiscPath.size()),
                    utf8Path.data(), utf8Length, nullptr, nullptr);
                log << "radardisc_path=" << utf8Path << "\r\n";
            }
        }

        // The script thread performs native sampling; the Present callback
        // consumes only its published snapshot and the decoded alpha mask.
        SetScaleformProbeEnabled(true);
        log << "runtime_probe_profile=runtime_api_validation\r\n";
        const ScaleformProbeStatus scaleformStatus = GetScaleformProbeStatus();
        log << "scripthookv_exports="
            << (scaleformStatus.requiredExportsResolved ? "resolved" : "unavailable") << "\r\n";
        log << "scripthookv_export_mask=0x" << std::hex
            << std::uppercase << scaleformStatus.resolvedExportMask
            << std::dec << "\r\n";
        log << "scripthookv_script_register_call_completed="
            << (scaleformStatus.scriptRegisterCallCompleted ? 1 : 0) << "\r\n";
        log << "scripthookv_script_main="
            << (scaleformStatus.scriptMainEntered ? "entered" : "not_entered_at_snapshot")
            << "\r\n";
        log << "present_callback_registration_requested="
            << (scaleformStatus.presentCallbackRegistrationRequested ? 1 : 0) << "\r\n";
        log << "present_callback_invoked="
            << (scaleformStatus.presentCallbackInvoked ? 1 : 0) << "\r\n";
        log << "runtime_overlay="
            << (scaleformStatus.presentCallbackRegistrationRequested
                ? "present_callback_registration_requested"
                : "callback_unavailable") << "\r\n";

        WriteLog(self, log.str());
        return 0;
    }
}
