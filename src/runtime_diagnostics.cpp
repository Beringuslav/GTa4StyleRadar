#include "gt4sr/runtime_diagnostics.hpp"

#include "gt4sr/build_identity.hpp"
#include "gt4sr/radar_asset_paths.hpp"
#include "gt4sr/scripthookv_runtime_probe.hpp"

#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#pragma comment(lib, "Version.lib")

namespace
{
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

    void WriteLog(HMODULE module, const std::string& message)
    {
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
    DWORD WINAPI RuntimeDiagnosticsThread(LPVOID moduleParameter)
    {
        HMODULE self = static_cast<HMODULE>(moduleParameter);
        if (self == nullptr)
        {
            return 0;
        }

        std::ostringstream log;
        log << "\r\n[GTa4StyleRadar] runtime diagnostics start\r\n";

        PeImageIdentity identity{};
        if (!ReadMainModuleIdentity(identity))
        {
            log << "main_pe_identity=unavailable_or_not_x64\r\n";
            log << "runtime_hooks=disabled\r\n";
            WriteLog(self, log.str());
            return 0;
        }

        log << FormatIdentity(identity);

        VS_FIXEDFILEINFO fileVersion{};
        if (ReadMainModuleFileVersion(fileVersion))
        {
            log << FormatFileVersion(fileVersion);
        }
        else
        {
            log << "main_file_version=unavailable\r\n";
        }

        // No executable build has an approved gameplay-hook profile yet.
        // Version reporting is diagnostic only; unknown/unverified builds stay inert.
        log << "compatibility_profile=unverified\r\n";

        FileVersion scriptHookVersion{};
        const ModuleProbeStatus scriptHookStatus =
            ProbeLoadedModuleFileVersion(L"ScriptHookV.dll", scriptHookVersion);
        switch (scriptHookStatus)
        {
        case ModuleProbeStatus::NotLoaded:
            log << "scripthookv_module=not_loaded_at_probe\\r\\n";
            break;
        case ModuleProbeStatus::VersionUnavailable:
            log << "scripthookv_module=loaded\\r\\n";
            log << "scripthookv_file_version=unavailable\\r\\n";
            break;
        case ModuleProbeStatus::VersionAvailable:
            log << "scripthookv_module=loaded\\r\\n";
            log << "scripthookv_file_version="
                << scriptHookVersion.major << '.'
                << scriptHookVersion.minor << '.'
                << scriptHookVersion.build << '.'
                << scriptHookVersion.revision << "\\r\\n";
            break;
        case ModuleProbeStatus::InvalidArgument:
            log << "scripthookv_module_probe=invalid_argument\\r\\n";
            break;
        }

        // Point-in-time observation only; no Script Hook V exports are resolved or called.

        std::wstring radardiscPath;
        const bool radardiscFound = gt4sr::assets::ResolveRadardiscPath(self, radardiscPath);
        log << "radardisc_asset=" << (radardiscFound ? "found" : "missing_or_unreadable")
            << "\r\n";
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

        log << "runtime_hooks=disabled\r\n";
        WriteLog(self, log.str());
        return 0;
    }
}
