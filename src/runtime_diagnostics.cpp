#include "gt4sr/runtime_diagnostics.hpp"

#include "gt4sr/build_identity.hpp"
#include "gt4sr/pattern_scan.hpp"
#include "gt4sr/radar_asset_paths.hpp"

#include <array>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    constexpr std::array<std::uint8_t, 15> kBlipUpdateAnchor{
        0xF7, 0xD8, 0x48, 0x8D, 0x4C, 0x24, 0x50, 0x48,
        0x8B, 0xD7, 0x89, 0x44, 0x24, 0x5C, 0xE8
    };
    constexpr char kBlipUpdateMask[] = "xxxxxxxxxxxxxxx";

    constexpr std::array<std::uint8_t, 20> kAreaBlipBoundsAnchor{
        0x0F, 0x5B, 0xF0, 0xF3, 0x0F, 0x59, 0x35, 0x00,
        0x00, 0x00, 0x00, 0x0F, 0xC6, 0xF6, 0x00, 0x0F,
        0x29, 0x74, 0x24, 0x70
    };
    constexpr char kAreaBlipBoundsMask[] = "xxxxxxx????xxxxxxxxx";

    static_assert(sizeof(kBlipUpdateMask) - 1 == kBlipUpdateAnchor.size());
    static_assert(sizeof(kAreaBlipBoundsMask) - 1 == kAreaBlipBoundsAnchor.size());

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

    std::string FormatPatternResult(
        const char* name,
        const gt4sr::runtime::PatternScanResult& result,
        const gt4sr::runtime::PeSectionView& textSection)
    {
        std::ostringstream output;
        output << name << "_valid=" << (result.valid ? 1 : 0)
            << " matches=" << result.matchCount;

        if (result.firstOffset != gt4sr::runtime::PatternScanResult::NoMatch)
        {
            output << " first_offset=0x" << std::hex << std::uppercase
                << result.firstOffset
                << " first_address=0x"
                << reinterpret_cast<std::uintptr_t>(textSection.data + result.firstOffset);
        }

        output << "\r\n";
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

        PeSectionView textSection{};
        if (!ReadMainModuleSection(".text", textSection))
        {
            log << "main_text_section=unavailable_or_not_single_readable_region\r\n";
            log << "runtime_hooks=disabled\r\n";
            WriteLog(self, log.str());
            return 0;
        }

        log << "main_text_rva=0x" << std::hex << std::uppercase
            << textSection.virtualAddress
            << " size=0x" << textSection.size
            << " address=0x"
            << reinterpret_cast<std::uintptr_t>(textSection.data)
            << "\r\n";

        const auto blipResult = ScanMainModuleText({
            kBlipUpdateAnchor.data(),
            std::string_view(kBlipUpdateMask),
            kBlipUpdateAnchor.size()
        });
        log << FormatPatternResult("anchor_update_individual_blip_mid_function",
            blipResult, textSection);

        const auto areaResult = ScanMainModuleText({
            kAreaBlipBoundsAnchor.data(),
            std::string_view(kAreaBlipBoundsMask),
            kAreaBlipBoundsAnchor.size()
        });
        log << FormatPatternResult("anchor_area_blip_bounds_helper",
            areaResult, textSection);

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
                std::string utf8Path(static_cast<std::size_t>(utf8Length), '\\0');
                WideCharToMultiByte(
                    CP_UTF8, 0, radardiscPath.data(),
                    static_cast<int>(radardiscPath.size()),
                    utf8Path.data(), utf8Length, nullptr, nullptr);
                log << "radardisc_path=" << utf8Path << "\r\n";
            }
        }

        log << "anchor_note=FusionFix research anchors only; not function-entry hooks\r\n";
        log << "runtime_hooks=disabled\r\n";
        WriteLog(self, log.str());
        return 0;
    }
}
