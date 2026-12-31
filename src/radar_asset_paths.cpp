#include "gt4sr/radar_asset_paths.hpp"

#include <filesystem>
#include <vector>

namespace gt4sr::assets
{
    bool BuildRadardiscPath(
        std::wstring_view modulePath,
        std::wstring& result)
    {
        result.clear();
        if (modulePath.empty())
        {
            return false;
        }

        const std::filesystem::path moduleFile{ modulePath };
        if (!moduleFile.has_filename() || !moduleFile.has_parent_path())
        {
            return false;
        }

        const std::filesystem::path directory = moduleFile.parent_path();
        if (directory.empty())
        {
            return false;
        }

        result = (directory / L"radardisc" / L"radardisc.png").lexically_normal().wstring();
        return !result.empty();
    }

    bool BuildRadarringbackPath(std::wstring_view modulePath, std::wstring& result)
    {
        result.clear();
        if (modulePath.empty()) return false;
        const std::filesystem::path file{modulePath};
        if (!file.has_filename() || !file.has_parent_path()) return false;
        const auto dir=file.parent_path();
        if (dir.empty()) return false;
        result=(dir/L"radardisc"/L"radarringback.png").lexically_normal().wstring();
        return !result.empty();
    }
    bool ResolveRadarringbackPath(HMODULE module, std::wstring& result)
    {
        result.clear(); if(!module)return false;
        std::vector<wchar_t> path(512); constexpr std::size_t limit=32768;
        while(path.size()<=limit)
        {
            const DWORD n=GetModuleFileNameW(module,path.data(),static_cast<DWORD>(path.size()));
            if(!n)return false;
            if(n<path.size())
            {
                if(!BuildRadarringbackPath(std::wstring_view(path.data(),n),result))return false;
                const DWORD attr=GetFileAttributesW(result.c_str());
                return attr!=INVALID_FILE_ATTRIBUTES && (attr&FILE_ATTRIBUTE_DIRECTORY)==0;
            }
            if(path.size()==limit)break;
            path.resize(path.size()*2>limit?limit:path.size()*2);
        }
        return false;
    }

    bool ResolveRadardiscPath(
        HMODULE asiModule,
        std::wstring& result)
    {
        result.clear();
        if (asiModule == nullptr)
        {
            return false;
        }

        std::vector<wchar_t> modulePath(512);
        constexpr std::size_t maxCharacters = 32768;

        while (modulePath.size() <= maxCharacters)
        {
            const DWORD length = GetModuleFileNameW(
                asiModule,
                modulePath.data(),
                static_cast<DWORD>(modulePath.size()));

            if (length == 0)
            {
                return false;
            }

            if (static_cast<std::size_t>(length) < modulePath.size())
            {
                if (!BuildRadardiscPath(
                    std::wstring_view(modulePath.data(), length), result))
                {
                    return false;
                }

                const DWORD attributes = GetFileAttributesW(result.c_str());
                return attributes != INVALID_FILE_ATTRIBUTES &&
                    (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
            }

            if (modulePath.size() == maxCharacters)
            {
                break;
            }

            modulePath.resize(modulePath.size() * 2 > maxCharacters
                ? maxCharacters
                : modulePath.size() * 2);
        }

        return false;
    }
}
