#pragma once

#include <cstdint>

namespace gt4sr::runtime
{
    struct SpecialAbilityMeter
    {
        float remaining = 0.0f;
        float maximum = 0.0f;
        double normalized = 0.0;
    };

    // Reads the primary special-ability slot through game functions resolved
    // from unique executable signatures. Fails closed if either signature,
    // target function, player ped, or meter structure cannot be validated.
    class SpecialAbilityMeterReader
    {
    public:
        bool Read(int playerIndex, SpecialAbilityMeter& meter) noexcept;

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
        bool resolutionAttempted_ = false;
    };
}
