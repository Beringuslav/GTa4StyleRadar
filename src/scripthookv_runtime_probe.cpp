#include "gt4sr/scripthookv_runtime_probe.hpp"

#include <string>
#include <vector>

#pragma comment(lib, "Version.lib")

namespace gt4sr::runtime
{
    ModuleProbeStatus ProbeLoadedModuleFileVersion(
        const wchar_t* moduleName,
        FileVersion& version) noexcept
    {
        version = {};
        if (moduleName == nullptr || moduleName[0] == L'\\0')
        {
            return ModuleProbeStatus::InvalidArgument;
        }

        HMODULE module = GetModuleHandleW(moduleName);
        if (module == nullptr)
        {
            return ModuleProbeStatus::NotLoaded;
        }

        try
        {
            std::vector<wchar_t> path(512);
            constexpr std::size_t maxCharacters = 32768;
            DWORD pathLength = 0;

            while (path.size() <= maxCharacters)
            {
                pathLength = GetModuleFileNameW(
                    module, path.data(), static_cast<DWORD>(path.size()));
                if (pathLength == 0)
                {
                    return ModuleProbeStatus::VersionUnavailable;
                }
                if (pathLength < path.size())
                {
                    break;
                }
                if (path.size() == maxCharacters)
                {
                    return ModuleProbeStatus::VersionUnavailable;
                }
                path.resize(path.size() * 2 > maxCharacters
                    ? maxCharacters
                    : path.size() * 2);
            }

            if (pathLength == 0 || pathLength >= path.size())
            {
                return ModuleProbeStatus::VersionUnavailable;
            }

            const std::wstring modulePath(path.data(), pathLength);
            DWORD ignored = 0;
            const DWORD versionSize =
                GetFileVersionInfoSizeW(modulePath.c_str(), &ignored);
            if (versionSize == 0)
            {
                return ModuleProbeStatus::VersionUnavailable;
            }

            std::vector<std::uint8_t> versionData(versionSize);
            if (GetFileVersionInfoW(
                modulePath.c_str(), 0, versionSize, versionData.data()) == 0)
            {
                return ModuleProbeStatus::VersionUnavailable;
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
                return ModuleProbeStatus::VersionUnavailable;
            }

            version.major = HIWORD(fixedInfo->dwFileVersionMS);
            version.minor = LOWORD(fixedInfo->dwFileVersionMS);
            version.build = HIWORD(fixedInfo->dwFileVersionLS);
            version.revision = LOWORD(fixedInfo->dwFileVersionLS);
            return ModuleProbeStatus::VersionAvailable;
        }
        catch (...)
        {
            version = {};
            return ModuleProbeStatus::VersionUnavailable;
        }
    }
}
