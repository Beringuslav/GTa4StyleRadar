#include "gt4sr/special_ability_meter_reader.hpp"

#include "gt4sr/build_identity.hpp"
#include "gt4sr/pattern_scan.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace gt4sr::runtime
{
    namespace
    {
        // These signatures and structure fields follow the public
        // ScriptHookVDotNet NativeMemory implementation for GTA V builds
        // with the two-slot special-ability system (b2060 and later).
        // Runtime use is guarded by unique-match and executable-range checks.
        constexpr std::uint8_t kGetPlayerPedBytes[] = {
            0x8B, 0xC2, 0xB2, 0x01, 0x8B, 0xC8, 0xE8, 0x00, 0x00, 0x00,
            0x00, 0x48, 0x85, 0xC0, 0x74, 0x53, 0x8A, 0x88, 0x00, 0x00,
            0x00, 0x00, 0xF6, 0xC1, 0x01, 0x75, 0x05, 0xF6, 0xC1, 0x02,
            0x75, 0x43, 0x48
        };
        constexpr char kGetPlayerPedMask[] = "xxxxxxx????xxxxxxx????xxxxxxxxxxx";

        constexpr std::uint8_t kGetSpecialAbilityBytes[] = {
            0x0F, 0x84, 0x49, 0x01, 0x00, 0x00, 0x33, 0xD2, 0xE8,
            0x00, 0x00, 0x00, 0x00
        };
        constexpr char kGetSpecialAbilityMask[] = "xxxxxxxxx????";

        constexpr std::size_t kPlayerPedCallDisplacementOffset = 7;
        constexpr std::size_t kSpecialAbilityCallDisplacementOffset = 9;
        constexpr std::size_t kRemainingMeterOffset = 0x34;
        constexpr std::size_t kMaximumMeterOffset = 0x3C;

        bool IsExecutableAddress(std::uintptr_t address) noexcept
        {
            MEMORY_BASIC_INFORMATION info{};
            if (address == 0 ||
                VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info)) == 0 ||
                info.State != MEM_COMMIT ||
                info.Type != MEM_IMAGE ||
                (info.Protect & PAGE_GUARD) != 0)
            {
                return false;
            }

            const DWORD protection = info.Protect & 0xFF;
            return protection == PAGE_EXECUTE ||
                protection == PAGE_EXECUTE_READ ||
                protection == PAGE_EXECUTE_READWRITE ||
                protection == PAGE_EXECUTE_WRITECOPY;
        }

        bool ReadFloat(std::uintptr_t address, float& value) noexcept
        {
            value = 0.0f;
            if (address == 0)
            {
                return false;
            }

            SIZE_T bytesRead = 0;
            return ReadProcessMemory(
                GetCurrentProcess(),
                reinterpret_cast<const void*>(address),
                &value,
                sizeof(value),
                &bytesRead) != FALSE &&
                bytesRead == sizeof(value);
        }

        bool ResolveRelativeCall(
            const PeSectionView& text,
            std::size_t matchOffset,
            std::size_t displacementOffset,
            std::uintptr_t& target) noexcept
        {
            target = 0;
            if (text.data == nullptr ||
                displacementOffset < 1 ||
                displacementOffset > text.size ||
                sizeof(std::int32_t) > text.size - displacementOffset ||
                matchOffset > text.size - displacementOffset - sizeof(std::int32_t))
            {
                return false;
            }

            std::int32_t displacement = 0;
            std::memcpy(
                &displacement,
                text.data + matchOffset + displacementOffset,
                sizeof(displacement));

            const std::uintptr_t nextInstruction =
                reinterpret_cast<std::uintptr_t>(
                    text.data + matchOffset + displacementOffset + sizeof(displacement));
            const std::intptr_t signedTarget =
                static_cast<std::intptr_t>(nextInstruction) + displacement;
            if (signedTarget <= 0)
            {
                return false;
            }

            target = static_cast<std::uintptr_t>(signedTarget);
            return IsExecutableAddress(target);
        }

        template <std::size_t N, std::size_t M>
        PatternScanResult FindUnique(
            const PeSectionView& text,
            const std::uint8_t (&bytes)[N],
            const char (&mask)[M]) noexcept
        {
            static_assert(N == M - 1, "Pattern bytes and mask must have equal lengths");
            return ScanPattern(text.data, text.size, { bytes, mask, N });
        }
    }

    bool SpecialAbilityMeterReader::Normalize(
        float remaining,
        float maximum,
        double& normalized) noexcept
    {
        normalized = 0.0;
        if (!std::isfinite(remaining) ||
            !std::isfinite(maximum) ||
            remaining < 0.0f ||
            maximum <= 0.0f)
        {
            return false;
        }

        normalized = std::clamp(
            static_cast<double>(remaining) / static_cast<double>(maximum),
            0.0,
            1.0);
        return std::isfinite(normalized);
    }

    bool SpecialAbilityMeterReader::ResolveFunctions() noexcept
    {
        if (resolutionAttempted_)
        {
            return getPlayerPedAddress_ != nullptr &&
                getPrimarySpecialAbilityAddress_ != nullptr;
        }
        resolutionAttempted_ = true;

        PeSectionView text{};
        if (!ReadMainModuleSection(".text", text))
        {
            return false;
        }

        const PatternScanResult pedPattern =
            FindUnique(text, kGetPlayerPedBytes, kGetPlayerPedMask);
        const PatternScanResult abilityPattern =
            FindUnique(text, kGetSpecialAbilityBytes, kGetSpecialAbilityMask);
        if (!pedPattern.IsUnique() || !abilityPattern.IsUnique())
        {
            return false;
        }

        std::uintptr_t pedFunction = 0;
        std::uintptr_t abilityFunction = 0;
        if (!ResolveRelativeCall(
                text, pedPattern.firstOffset, kPlayerPedCallDisplacementOffset, pedFunction) ||
            !ResolveRelativeCall(
                text, abilityPattern.firstOffset, kSpecialAbilityCallDisplacementOffset,
                abilityFunction))
        {
            return false;
        }

        static_assert(sizeof(getPlayerPedAddress_) == sizeof(pedFunction));
        static_assert(sizeof(getPrimarySpecialAbilityAddress_) == sizeof(abilityFunction));
        getPlayerPedAddress_ = reinterpret_cast<GetPlayerPedAddressFn>(pedFunction);
        getPrimarySpecialAbilityAddress_ =
            reinterpret_cast<GetPrimarySpecialAbilityAddressFn>(abilityFunction);
        return true;
    }

    bool SpecialAbilityMeterReader::Read(
        int playerIndex,
        SpecialAbilityMeter& meter) noexcept
    {
        meter = {};
        if (playerIndex < 0 || !ResolveFunctions())
        {
            return false;
        }

        const std::uintptr_t pedAddress = getPlayerPedAddress_(playerIndex);
        if (pedAddress == 0)
        {
            return false;
        }

        const std::uintptr_t meterAddress =
            getPrimarySpecialAbilityAddress_(pedAddress, 0);
        if (meterAddress == 0 ||
            meterAddress > std::numeric_limits<std::uintptr_t>::max() - kMaximumMeterOffset)
        {
            return false;
        }

        float remaining = 0.0f;
        float maximum = 0.0f;
        if (!ReadFloat(meterAddress + kRemainingMeterOffset, remaining) ||
            !ReadFloat(meterAddress + kMaximumMeterOffset, maximum))
        {
            return false;
        }

        double normalized = 0.0;
        if (!Normalize(remaining, maximum, normalized))
        {
            return false;
        }

        meter.remaining = remaining;
        meter.maximum = maximum;
        meter.normalized = normalized;
        return true;
    }
}
