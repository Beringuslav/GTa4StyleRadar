#include "gt4sr/radar_asset_paths.hpp"

#include <filesystem>
#include <vector>

namespace gt4sr::assets
{
    bool BuildRadardiscPath(std::wstring_view modulePath, std::wstring& result)
    {
        result.clear();
        if (modulePath.empty()) return false;
        const std::filesystem::path moduleFile{ modulePath };
        if (!moduleFile.has_filename() || !moduleFile.has_parent_path()) return false;
        const auto directory = moduleFile.parent_path();
        if (directory.empty()) return false;
        result = (directory / L"radardisc" / L"radardisc.png").lexically_normal().wstring();
        return !result.empty();
    }

    bool BuildRadarringbackPath(std::wstring_view modulePath, std::wstring& result)
    {
        result.clear();
        if (modulePath.empty()) return false;
        const std::filesystem::path moduleFile{ modulePath };
        if (!moduleFile.has_filename() || !moduleFile.has_parent_path()) return false;
        const auto directory = moduleFile.parent_path();
        if (directory.empty()) return false;
        result = (directory / L"radardisc" / L"radarringback.png").lexically_normal().wstring();
        return !result.empty();
    }

    bool ResolveRadardiscPathFromModulePath(std::wstring_view modulePath, std::wstring& result)
    {
        if (!BuildRadardiscPath(modulePath, result)) return false;
        const DWORD attributes = GetFileAttributesW(result.c_str());
        return attributes != INVALID_FILE_ATTRIBUTES &&
            (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
    }

    bool ResolveRadarringbackPathFromModulePath(std::wstring_view modulePath, std::wstring& result)
    {
        if (!BuildRadarringbackPath(modulePath, result)) return false;
        const DWORD attributes = GetFileAttributesW(result.c_str());
        return attributes != INVALID_FILE_ATTRIBUTES &&
            (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
    }

    namespace
    {
        bool GetModulePath(HMODULE module, std::wstring& result)
        {
            result.clear();
            if (module == nullptr) return false;
            std::vector<wchar_t> buffer(512);
            constexpr std::size_t maxCharacters = 32768;
            while (buffer.size() <= maxCharacters)
            {
                const DWORD length = GetModuleFileNameW(
                    module, buffer.data(), static_cast<DWORD>(buffer.size()));
                if (length == 0) return false;
                if (static_cast<std::size_t>(length) < buffer.size())
                {
                    result.assign(buffer.data(), length);
                    return true;
                }
                if (buffer.size() == maxCharacters) break;
                buffer.resize(buffer.size() * 2 > maxCharacters
                    ? maxCharacters : buffer.size() * 2);
            }
            return false;
        }
    }

    bool ResolveRadardiscPath(HMODULE module, std::wstring& result)
    {
        std::wstring modulePath;
        if (!GetModulePath(module, modulePath))
        {
            result.clear();
            return false;
        }
        return ResolveRadardiscPathFromModulePath(modulePath, result);
    }

    bool ResolveRadarringbackPath(HMODULE module, std::wstring& result)
    {
        std::wstring modulePath;
        if (!GetModulePath(module, modulePath))
        {
            result.clear();
            return false;
        }
        return ResolveRadarringbackPathFromModulePath(modulePath, result);
    }
}
