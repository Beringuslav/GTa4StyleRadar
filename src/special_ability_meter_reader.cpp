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
        // Signature families and structure fields are adapted from the
        // public ScriptHookVDotNet NativeMemory implementation. The scanner
        // selects the layout from executable code, not a version-number gate.
        constexpr std::uint8_t kGetPlayerPedBytes[] = {
            0x8B, 0xC2, 0xB2, 0x01, 0x8B, 0xC8, 0xE8, 0x00, 0x00, 0x00,
            0x00, 0x48, 0x85, 0xC0, 0x74, 0x53, 0x8A, 0x88, 0x00, 0x00,
            0x00, 0x00, 0xF6, 0xC1, 0x01, 0x75, 0x05, 0xF6, 0xC1, 0x02,
            0x75, 0x43, 0x48
        };
        constexpr char kGetPlayerPedMask[] = "xxxxxxx????xxxxxxx????xxxxxxxxxxx";

        // Dual-slot layout: resolve the relative call target after E8.
        constexpr std::uint8_t kDualSlotAbilityBytes[] = {
            0x0F, 0x84, 0x49, 0x01, 0x00, 0x00, 0x33, 0xD2, 0xE8
        };
        constexpr char kDualSlotAbilityMask[] = "xxxxxxxxx";

        // Single-slot layout: the pointer offset is stored immediately after
        // this instruction sequence, matching NativeMemory's legacy path.
        constexpr std::uint8_t kSingleSlotAbilityBytes[] = {
            0x0F, 0x84, 0x46, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x9B
        };
        constexpr char kSingleSlotAbilityMask[] = "xxxxxxxxx";

        constexpr std::size_t kPlayerPedCallDisplacementOffset = 7;
        constexpr std::size_t kAbilityCallDisplacementOffset = 9;
        constexpr std::size_t kSingleSlotOffsetValueOffset = 9;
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

        // The signatures are build-sensitive. A unique byte match and an
        // executable target are necessary but cannot prove that a call is safe.
        // Keep access violations at this external boundary from terminating
        // the host game; report the fault and leave the meter unavailable.
        bool TryGetPlayerPedAddress(
            std::uintptr_t(__fastcall* function)(int),
            int playerIndex,
            std::uintptr_t& address) noexcept
        {
            address = 0;
            if (function == nullptr)
            {
                return false;
            }

            std::uintptr_t result = 0;
            __try
            {
                result = function(playerIndex);
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return false;
            }
            address = result;
            return true;
        }

        bool TryGetAbilityAddress(
            std::uintptr_t(__fastcall* function)(std::uintptr_t, int),
            std::uintptr_t pedAddress,
            int slot,
            std::uintptr_t& address) noexcept
        {
            address = 0;
            if (function == nullptr)
            {
                return false;
            }

            std::uintptr_t result = 0;
            __try
            {
                result = function(pedAddress, slot);
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return false;
            }
            address = result;
            return true;
        }

        bool ReadMemory(
            std::uintptr_t address,
            void* destination,
            std::size_t size) noexcept
        {
            if (address == 0 || destination == nullptr || size == 0 ||
                address > std::numeric_limits<std::uintptr_t>::max() - size)
            {
                return false;
            }

            SIZE_T bytesRead = 0;
            return ReadProcessMemory(
                GetCurrentProcess(),
                reinterpret_cast<const void*>(address),
                destination,
                size,
                &bytesRead) != FALSE && bytesRead == size;
        }

        bool ReadFloat(std::uintptr_t address, float& value) noexcept
        {
            value = 0.0f;
            return ReadMemory(address, &value, sizeof(value));
        }

        bool ResolveRelativeCall(
            const PeSectionView& text,
            std::size_t matchOffset,
            std::size_t displacementOffset,
            std::uintptr_t& target) noexcept
        {
            target = 0;
            if (text.data == nullptr ||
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

        bool ReadSingleSlotOffset(
            const PeSectionView& text,
            std::size_t matchOffset,
            std::uintptr_t& offset) noexcept
        {
            offset = 0;
            if (text.data == nullptr ||
                matchOffset > text.size ||
                kSingleSlotOffsetValueOffset > text.size - matchOffset ||
                sizeof(std::int32_t) >
                    text.size - matchOffset - kSingleSlotOffsetValueOffset)
            {
                return false;
            }

            std::int32_t signedOffset = 0;
            std::memcpy(
                &signedOffset,
                text.data + matchOffset + kSingleSlotOffsetValueOffset,
                sizeof(signedOffset));
            if (signedOffset <= 0)
            {
                return false;
            }

            offset = static_cast<std::uintptr_t>(signedOffset);
            return true;
        }
    }

    SpecialAbilityAccessMode SelectSpecialAbilityAccessMode(
        std::size_t dualSlotMatchCount,
        std::size_t singleSlotMatchCount) noexcept
    {
        if (dualSlotMatchCount == 1 && singleSlotMatchCount == 0)
        {
            return SpecialAbilityAccessMode::DualSlotFunction;
        }
        if (dualSlotMatchCount == 0 && singleSlotMatchCount == 1)
        {
            return SpecialAbilityAccessMode::SingleSlotOffset;
        }
        return SpecialAbilityAccessMode::Unsupported;
    }

    const char* SpecialAbilityAccessModeName(SpecialAbilityAccessMode mode) noexcept
    {
        switch (mode)
        {
        case SpecialAbilityAccessMode::SingleSlotOffset: return "single_slot";
        case SpecialAbilityAccessMode::DualSlotFunction: return "dual_slot";
        default: return "unsupported";
        }
    }

    const char* SpecialAbilityReaderStatusName(SpecialAbilityReaderStatus status) noexcept
    {
        switch (status)
        {
        case SpecialAbilityReaderStatus::NotAttempted: return "not_attempted";
        case SpecialAbilityReaderStatus::MainTextUnavailable: return "main_text_unavailable";
        case SpecialAbilityReaderStatus::PlayerPedSignatureMissing: return "player_ped_signature_missing";
        case SpecialAbilityReaderStatus::PlayerPedSignatureAmbiguous: return "player_ped_signature_ambiguous";
        case SpecialAbilityReaderStatus::LayoutSignatureScanInvalid: return "layout_signature_scan_invalid";
        case SpecialAbilityReaderStatus::LayoutSignatureMissing: return "layout_signature_missing";
        case SpecialAbilityReaderStatus::LayoutSignatureAmbiguous: return "layout_signature_ambiguous";
        case SpecialAbilityReaderStatus::LayoutSignaturesConflicting: return "layout_signatures_conflicting";
        case SpecialAbilityReaderStatus::PlayerPedTargetInvalid: return "player_ped_target_invalid";
        case SpecialAbilityReaderStatus::AbilityTargetInvalid: return "ability_target_invalid";
        case SpecialAbilityReaderStatus::SingleSlotOffsetInvalid: return "single_slot_offset_invalid";
        case SpecialAbilityReaderStatus::PlayerPedUnavailable: return "player_ped_unavailable";
        case SpecialAbilityReaderStatus::PlayerPedAccessorFault: return "player_ped_accessor_fault";
        case SpecialAbilityReaderStatus::AbilityAccessorFault: return "ability_accessor_fault";
        case SpecialAbilityReaderStatus::MeterPointerUnavailable: return "meter_pointer_unavailable";
        case SpecialAbilityReaderStatus::MeterMemoryReadFailed: return "meter_memory_read_failed";
        case SpecialAbilityReaderStatus::MeterValuesInvalid: return "meter_values_invalid";
        case SpecialAbilityReaderStatus::Ready: return "ready";
        }
        return "unknown";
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
                accessMode_ != SpecialAbilityAccessMode::Unsupported;
        }
        resolutionAttempted_ = true;

        PeSectionView text{};
        if (!ReadMainModuleSection(".text", text))
        {
            status_ = SpecialAbilityReaderStatus::MainTextUnavailable;
            return false;
        }

        const PatternScanResult pedPattern =
            FindUnique(text, kGetPlayerPedBytes, kGetPlayerPedMask);
        const PatternScanResult dualSlotPattern =
            FindUnique(text, kDualSlotAbilityBytes, kDualSlotAbilityMask);
        const PatternScanResult singleSlotPattern =
            FindUnique(text, kSingleSlotAbilityBytes, kSingleSlotAbilityMask);

        if (!pedPattern.valid || !dualSlotPattern.valid || !singleSlotPattern.valid)
        {
            status_ = SpecialAbilityReaderStatus::LayoutSignatureScanInvalid;
            return false;
        }
        if (pedPattern.matchCount == 0)
        {
            status_ = SpecialAbilityReaderStatus::PlayerPedSignatureMissing;
            return false;
        }
        if (pedPattern.matchCount != 1)
        {
            status_ = SpecialAbilityReaderStatus::PlayerPedSignatureAmbiguous;
            return false;
        }
        if (dualSlotPattern.matchCount == 0 && singleSlotPattern.matchCount == 0)
        {
            status_ = SpecialAbilityReaderStatus::LayoutSignatureMissing;
            return false;
        }
        if (dualSlotPattern.matchCount > 1 || singleSlotPattern.matchCount > 1)
        {
            status_ = SpecialAbilityReaderStatus::LayoutSignatureAmbiguous;
            return false;
        }
        if (dualSlotPattern.matchCount != 0 && singleSlotPattern.matchCount != 0)
        {
            status_ = SpecialAbilityReaderStatus::LayoutSignaturesConflicting;
            return false;
        }

        accessMode_ = SelectSpecialAbilityAccessMode(
            dualSlotPattern.matchCount,
            singleSlotPattern.matchCount);
        if (accessMode_ == SpecialAbilityAccessMode::Unsupported)
        {
            status_ = SpecialAbilityReaderStatus::LayoutSignatureMissing;
            return false;
        }

        std::uintptr_t pedFunction = 0;
        if (!ResolveRelativeCall(
            text, pedPattern.firstOffset, kPlayerPedCallDisplacementOffset, pedFunction))
        {
            accessMode_ = SpecialAbilityAccessMode::Unsupported;
            status_ = SpecialAbilityReaderStatus::PlayerPedTargetInvalid;
            return false;
        }

        if (accessMode_ == SpecialAbilityAccessMode::DualSlotFunction)
        {
            std::uintptr_t abilityFunction = 0;
            if (!ResolveRelativeCall(
                text, dualSlotPattern.firstOffset, kAbilityCallDisplacementOffset,
                abilityFunction))
            {
                accessMode_ = SpecialAbilityAccessMode::Unsupported;
                status_ = SpecialAbilityReaderStatus::AbilityTargetInvalid;
                return false;
            }

            static_assert(sizeof(getPrimarySpecialAbilityAddress_) == sizeof(abilityFunction));
            getPrimarySpecialAbilityAddress_ =
                reinterpret_cast<GetPrimarySpecialAbilityAddressFn>(abilityFunction);
        }
        else if (!ReadSingleSlotOffset(
            text, singleSlotPattern.firstOffset, singleSlotPointerOffset_))
        {
            accessMode_ = SpecialAbilityAccessMode::Unsupported;
            status_ = SpecialAbilityReaderStatus::SingleSlotOffsetInvalid;
            return false;
        }

        static_assert(sizeof(getPlayerPedAddress_) == sizeof(pedFunction));
        getPlayerPedAddress_ = reinterpret_cast<GetPlayerPedAddressFn>(pedFunction);
        status_ = SpecialAbilityReaderStatus::Ready;
        return true;
    }

    bool SpecialAbilityMeterReader::Read(
        int playerIndex,
        SpecialAbilityMeter& meter) noexcept
    {
        meter = {};
        if (playerIndex < 0)
        {
            status_ = SpecialAbilityReaderStatus::PlayerPedUnavailable;
            return false;
        }
        if (!ResolveFunctions())
        {
            return false;
        }

        std::uintptr_t pedAddress = 0;
        if (!TryGetPlayerPedAddress(getPlayerPedAddress_, playerIndex, pedAddress))
        {
            status_ = SpecialAbilityReaderStatus::PlayerPedAccessorFault;
            return false;
        }
        if (pedAddress == 0)
        {
            status_ = SpecialAbilityReaderStatus::PlayerPedUnavailable;
            return false;
        }

        std::uintptr_t meterAddress = 0;
        if (accessMode_ == SpecialAbilityAccessMode::DualSlotFunction)
        {
            if (!TryGetAbilityAddress(
                getPrimarySpecialAbilityAddress_, pedAddress, 0, meterAddress))
            {
                status_ = SpecialAbilityReaderStatus::AbilityAccessorFault;
                return false;
            }
        }
        else if (accessMode_ == SpecialAbilityAccessMode::SingleSlotOffset)
        {
            if (pedAddress >
                std::numeric_limits<std::uintptr_t>::max() - singleSlotPointerOffset_)
            {
                status_ = SpecialAbilityReaderStatus::MeterPointerUnavailable;
                return false;
            }

            if (!ReadMemory(
                pedAddress + singleSlotPointerOffset_,
                &meterAddress,
                sizeof(meterAddress)))
            {
                status_ = SpecialAbilityReaderStatus::MeterMemoryReadFailed;
                return false;
            }
        }

        if (meterAddress == 0 ||
            meterAddress % alignof(float) != 0 ||
            meterAddress > std::numeric_limits<std::uintptr_t>::max() - kMaximumMeterOffset)
        {
            status_ = SpecialAbilityReaderStatus::MeterPointerUnavailable;
            return false;
        }

        float remaining = 0.0f;
        float maximum = 0.0f;
        if (!ReadFloat(meterAddress + kRemainingMeterOffset, remaining) ||
            !ReadFloat(meterAddress + kMaximumMeterOffset, maximum))
        {
            status_ = SpecialAbilityReaderStatus::MeterMemoryReadFailed;
            return false;
        }

        double normalized = 0.0;
        if (!Normalize(remaining, maximum, normalized))
        {
            status_ = SpecialAbilityReaderStatus::MeterValuesInvalid;
            return false;
        }

        meter.remaining = remaining;
        meter.maximum = maximum;
        meter.normalized = normalized;
        status_ = SpecialAbilityReaderStatus::Ready;
        return true;
    }
}
