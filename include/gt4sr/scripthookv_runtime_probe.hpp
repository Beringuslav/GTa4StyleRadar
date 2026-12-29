#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <cstdint>

namespace gt4sr::runtime
{
    struct FileVersion
    {
        std::uint16_t major = 0;
        std::uint16_t minor = 0;
        std::uint16_t build = 0;
        std::uint16_t revision = 0;
    };

    enum class ModuleProbeStatus
    {
        NotLoaded,
        VersionUnavailable,
        VersionAvailable,
        InvalidArgument
    };

    // Observes an already loaded module only. Does not load the DLL or resolve exports.
    ModuleProbeStatus ProbeLoadedModuleFileVersion(
        const wchar_t* moduleName,
        FileVersion& version) noexcept;
}
