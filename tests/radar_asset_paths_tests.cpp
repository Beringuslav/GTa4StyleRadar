#include "gt4sr/radar_asset_paths.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <iostream>
#include <string>
#include <vector>

namespace
{
    int failures = 0;

    void Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    }

    std::wstring GetModulePath(HMODULE module)
    {
        std::vector<wchar_t> buffer(512);
        while (buffer.size() <= 32768)
        {
            const DWORD length = GetModuleFileNameW(module, buffer.data(),
                static_cast<DWORD>(buffer.size()));
            if (length == 0) return {};
            if (static_cast<std::size_t>(length) < buffer.size())
                return std::wstring(buffer.data(), length);
            if (buffer.size() == 32768) break;
            buffer.resize(buffer.size() * 2 > 32768 ? 32768 : buffer.size() * 2);
        }
        return {};
    }

    bool WriteFixtureFile(const std::wstring& path)
    {
        HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
            CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) return false;
        const char marker = 'x';
        DWORD written = 0;
        const bool ok = WriteFile(file, &marker, 1, &written, nullptr) != FALSE && written == 1;
        CloseHandle(file);
        return ok;
    }
}

int main()
{
    using namespace gt4sr::assets;

    std::wstring path;
    Check(BuildRadardiscPath(L"C:\\Games\\GTA V\\GTa4StyleRadar.asi", path),
        "ASI-relative radar disc path is built");
    Check(path == L"C:\\Games\\GTA V\\radardisc\\radardisc.png",
        "disc path is beside the ASI");
    std::wstring backingPath;
    Check(BuildRadarringbackPath(L"C:\\Games\\GTA V\\GTa4StyleRadar.asi", backingPath),
        "backing path is built");
    Check(backingPath == L"C:\\Games\\GTA V\\radardisc\\radarringback.png",
        "backing asset uses the same asset folder");
    Check(!BuildRadardiscPath(L"", path) && path.empty(),
        "empty module path is rejected and clears output");
    Check(!BuildRadardiscPath(L"GTa4StyleRadar.asi", path),
        "module path without a directory is rejected");

    wchar_t tempRoot[MAX_PATH]{};
    Check(GetTempPathW(MAX_PATH, tempRoot) != 0, "temporary directory is available");
    wchar_t uniquePath[MAX_PATH]{};
    bool fixtureReady = false;
    if (GetTempFileNameW(tempRoot, L"g4r", 0, uniquePath) != 0)
    {
        DeleteFileW(uniquePath);
        fixtureReady = CreateDirectoryW(uniquePath, nullptr) != FALSE;
    }

    if (fixtureReady)
    {
        const std::wstring fixtureDirectory = std::wstring(uniquePath) + L"\\fixture";
        const std::wstring assetDirectory = fixtureDirectory + L"\\radardisc";
        Check(CreateDirectoryW(fixtureDirectory.c_str(), nullptr) != FALSE,
            "isolated fixture directory is created");
        Check(CreateDirectoryW(assetDirectory.c_str(), nullptr) != FALSE,
            "isolated fixture asset directory is created");
        const std::wstring fakeModule = fixtureDirectory + L"\\GTa4StyleRadar.asi";
        std::wstring expectedDisc, expectedBacking;
        Check(BuildRadardiscPath(fakeModule, expectedDisc), "fixture disc path is built");
        Check(BuildRadarringbackPath(fakeModule, expectedBacking), "fixture backing path is built");

        std::wstring missing;
        Check(!ResolveRadardiscPathFromModulePath(fakeModule, missing),
            "missing fixture disc is reported");
        Check(missing == expectedDisc, "missing disc retains its expected path");
        Check(!ResolveRadarringbackPathFromModulePath(fakeModule, missing),
            "missing fixture backing is reported");
        Check(missing == expectedBacking, "missing backing retains its expected path");

        Check(WriteFixtureFile(expectedDisc), "dummy disc is written only in temp directory");
        Check(WriteFixtureFile(expectedBacking), "dummy backing is written only in temp directory");
        Check(ResolveRadardiscPathFromModulePath(fakeModule, missing),
            "existing fixture disc resolves");
        Check(missing == expectedDisc, "fixture disc resolves to exact path");
        Check(ResolveRadarringbackPathFromModulePath(fakeModule, missing),
            "existing fixture backing resolves");
        Check(missing == expectedBacking, "fixture backing resolves to exact path");

        DeleteFileW(expectedDisc.c_str());
        DeleteFileW(expectedBacking.c_str());
        RemoveDirectoryW(assetDirectory.c_str());
        RemoveDirectoryW(fixtureDirectory.c_str());
        RemoveDirectoryW(uniquePath);
    }
    else
    {
        Check(false, "isolated temporary fixture directory can be created");
    }

    const HMODULE testModule = GetModuleHandleW(nullptr);
    Check(testModule != nullptr, "test module handle is available");
    if (testModule != nullptr)
    {
        const std::wstring modulePath = GetModulePath(testModule);
        std::wstring expectedDisc, expectedBacking, resolved;
        Check(BuildRadardiscPath(modulePath, expectedDisc), "real output disc path is built");
        Check(BuildRadarringbackPath(modulePath, expectedBacking), "real output backing path is built");
        Check(ResolveRadardiscPath(testModule, resolved),
            "packaged radar disc exists beside the test executable");
        Check(resolved == expectedDisc, "packaged disc resolves to expected path");
        Check(ResolveRadarringbackPath(testModule, resolved),
            "packaged radar backing exists beside the test executable");
        Check(resolved == expectedBacking, "packaged backing resolves to expected path");
    }

    if (failures != 0)
    {
        std::cerr << failures << " radar asset path test(s) failed.\n";
        return 1;
    }
    std::cout << "All radar asset path tests passed.\n";
    return 0;
}
