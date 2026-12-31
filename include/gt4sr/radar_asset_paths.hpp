#pragma once

#include <string>
#include <string_view>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace gt4sr::assets
{
    // Builds <ASI directory>\\radardisc\\radardisc.png from the module path.
    // The returned path is independent of the process working directory.
    bool BuildRadardiscPath(
        std::wstring_view modulePath,
        std::wstring& result);

    // Resolves the ASI-relative asset path and verifies that it exists as a
    // regular file. On a missing file, result still contains the expected path.
    bool ResolveRadardiscPath(
        HMODULE asiModule,
        std::wstring& result);
    bool BuildRadarringbackPath(std::wstring_view modulePath, std::wstring& result);
    bool ResolveRadarringbackPath(HMODULE asiModule, std::wstring& result);

    // Path-based resolvers allow isolated tests without touching packaged assets.
    bool ResolveRadardiscPathFromModulePath(std::wstring_view modulePath, std::wstring& result);
    bool ResolveRadarringbackPathFromModulePath(std::wstring_view modulePath, std::wstring& result);
}
