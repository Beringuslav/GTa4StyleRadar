#include "gt4sr/radar_asset_paths.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <fstream>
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
            const DWORD length = GetModuleFileNameW(
                module, buffer.data(), static_cast<DWORD>(buffer.size()));
            if (length == 0)
            {
                return {};
            }
            if (static_cast<std::size_t>(length) < buffer.size())
            {
                return std::wstring(buffer.data(), length);
            }
            if (buffer.size() == 32768)
            {
                break;
            }
            buffer.resize(buffer.size() * 2 > 32768 ? 32768 : buffer.size() * 2);
        }
        return {};
    }
}

int main()
{
    using gt4sr::assets::BuildRadardiscPath;
    using gt4sr::assets::ResolveRadardiscPath;

    std::wstring path;
    Check(BuildRadardiscPath(
        L"C:\\Games\\GTA V\\GTa4StyleRadar.asi", path),
        "ASI-relative radar disc path is built");
    Check(path == L"C:\\Games\\GTA V\\radardisc\\radardisc.png",
        "asset path is resolved beside the ASI, not the current directory");

    Check(!BuildRadardiscPath(L"", path),
        "empty module path is rejected");
    Check(path.empty(),
        "failed path construction clears previous output");

    Check(!BuildRadardiscPath(L"GTa4StyleRadar.asi", path),
        "module path without a directory is rejected");

    HMODULE module = GetModuleHandleW(nullptr);
    Check(module != nullptr, "test module handle is available");
    if (module != nullptr)
    {
        const std::wstring modulePath = GetModulePath(module);
        std::wstring expectedPath;
        Check(BuildRadardiscPath(modulePath, expectedPath),
            "test module asset path is constructed");

        const std::size_t separator = expectedPath.find_last_of(L"\\/");
        const std::wstring assetDirectory = separator == std::wstring::npos
            ? std::wstring{}
            : expectedPath.substr(0, separator);

        if (!assetDirectory.empty())
        {
            CreateDirectoryW(assetDirectory.c_str(), nullptr);
            HANDLE dummy = CreateFileW(
                expectedPath.c_str(),
                GENERIC_WRITE,
                FILE_SHARE_READ,
                nullptr,
                CREATE_ALWAYS,
                FILE_ATTRIBUTE_NORMAL,
                nullptr);

            if (dummy != INVALID_HANDLE_VALUE)
            {
                const char marker = 'x';
                DWORD written = 0;
                WriteFile(dummy, &marker, 1, &written, nullptr);
                CloseHandle(dummy);
            }

            std::wstring resolved;
            Check(ResolveRadardiscPath(module, resolved),
                "existing ASI-relative asset file is found");
            Check(resolved == expectedPath,
                "resolved path matches expected ASI-relative path");

            DeleteFileW(expectedPath.c_str());
            RemoveDirectoryW(assetDirectory.c_str());
        }
        else
        {
            Check(false, "test asset directory can be determined");
        }

        std::wstring missing;
        Check(!ResolveRadardiscPath(module, missing),
            "missing radar disc asset is reported without crashing");
        Check(missing == expectedPath,
            "missing asset still reports its expected path");
    }

    if (failures != 0)
    {
        std::cerr << failures << " radar asset path test(s) failed.\n";
        return 1;
    }

    std::cout << "All radar asset path tests passed.\n";
    return 0;
}
