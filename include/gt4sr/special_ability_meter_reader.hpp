#pragma once

#include <cstddef>
#include <cstdint>

namespace gt4sr::runtime
{
    enum class SpecialAbilityAccessMode
    {
        Unsupported,
        SingleSlotOffset,
        DualSlotFunction
    };

    enum class SpecialAbilityReaderStatus
    {
        NotAttempted,
        MainTextUnavailable,
        PlayerPedSignatureMissing,
        PlayerPedSignatureAmbiguous,
        LayoutSignatureScanInvalid,
        LayoutSignatureMissing,
        LayoutSignatureAmbiguous,
        LayoutSignaturesConflicting,
        PlayerPedTargetInvalid,
        AbilityTargetInvalid,
        SingleSlotOffsetInvalid,
        PlayerPedUnavailable,
        PlayerPedAccessorFault,
        AbilityAccessorFault,
        MeterPointerUnavailable,
        MeterMemoryReadFailed,
        MeterValuesInvalid,
        Ready
    };

    const char* SpecialAbilityReaderStatusName(SpecialAbilityReaderStatus status) noexcept;

    // Selects a layout only when exactly one independently scanned signature
    // family is present. Missing or ambiguous matches fail closed.
    SpecialAbilityAccessMode SelectSpecialAbilityAccessMode(
        std::size_t dualSlotMatchCount,
        std::size_t singleSlotMatchCount) noexcept;
    const char* SpecialAbilityAccessModeName(SpecialAbilityAccessMode mode) noexcept;

    struct SpecialAbilityMeter
    {
        float remaining = 0.0f;
        float maximum = 0.0f;
        double normalized = 0.0;
    };

    // Resolves the active special-ability layout from executable signatures.
    // Supports both the older single-slot pointer field and the newer
    // dual-slot accessor function without relying on a game-version label.
    // Every address and meter value is validated before it is read.
    class SpecialAbilityMeterReader
    {
    public:
        bool Read(int playerIndex, SpecialAbilityMeter& meter) noexcept;
        SpecialAbilityAccessMode GetAccessMode() const noexcept { return accessMode_; }
        SpecialAbilityReaderStatus GetStatus() const noexcept { return status_; }

        static bool Normalize(
            float remaining,
            float maximum,
            double& normalized) noexcept;

    private:
        using GetPlayerPedAddressFn = std::uintptr_t(__fastcall*)(int);
        using GetPrimarySpecialAbilityAddressFn =
            std::uintptr_t(__fastcall*)(std::uintptr_t, int);

        bool ResolveFunctions() noexcept;

        GetPlayerPedAddressFn getPlayerPedAddress_ = nullptr;
        GetPrimarySpecialAbilityAddressFn getPrimarySpecialAbilityAddress_ = nullptr;
        SpecialAbilityAccessMode accessMode_ = SpecialAbilityAccessMode::Unsupported;
        std::uintptr_t singleSlotPointerOffset_ = 0;
        bool resolutionAttempted_ = false;
        SpecialAbilityReaderStatus status_ = SpecialAbilityReaderStatus::NotAttempted;
    };
}
