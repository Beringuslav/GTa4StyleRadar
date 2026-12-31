#include "gt4sr/special_ability_meter_reader.hpp"

#include <cmath>
#include <iostream>
#include <string>
#include <limits>

int main()
{
    using namespace gt4sr::runtime;

    int failures = 0;
    const auto check = [&failures](bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    };

    check(std::string(SpecialAbilityAccessModeName(SpecialAbilityAccessMode::Unsupported)) == "unsupported",
        "unsupported layout has a stable diagnostic label");
    check(std::string(SpecialAbilityAccessModeName(SpecialAbilityAccessMode::SingleSlotOffset)) == "single_slot",
        "single-slot layout has a stable diagnostic label");
    check(std::string(SpecialAbilityAccessModeName(SpecialAbilityAccessMode::DualSlotFunction)) == "dual_slot",
        "dual-slot layout has a stable diagnostic label");
    check(std::string(SpecialAbilityReaderStatusName(SpecialAbilityReaderStatus::NotAttempted)) == "not_attempted",
        "not-attempted reader state has a stable diagnostic label");
    check(std::string(SpecialAbilityReaderStatusName(SpecialAbilityReaderStatus::LayoutSignatureMissing)) == "layout_signature_missing",
        "missing layout signature has a stable diagnostic label");
    check(std::string(SpecialAbilityReaderStatusName(SpecialAbilityReaderStatus::PlayerPedTargetInvalid)) == "player_ped_target_invalid",
        "invalid player-ped target has a stable diagnostic label");
    check(std::string(SpecialAbilityReaderStatusName(SpecialAbilityReaderStatus::MeterValuesInvalid)) == "meter_values_invalid",
        "invalid live meter values have a stable diagnostic label");
    check(std::string(SpecialAbilityReaderStatusName(SpecialAbilityReaderStatus::PlayerPedAccessorFault)) == "player_ped_accessor_fault",
        "player-ped accessor faults have a stable diagnostic label");
    check(std::string(SpecialAbilityReaderStatusName(SpecialAbilityReaderStatus::AbilityAccessorFault)) == "ability_accessor_fault",
        "ability accessor faults have a stable diagnostic label");

    check(SelectSpecialAbilityAccessMode(1, 0) ==
        SpecialAbilityAccessMode::DualSlotFunction,
        "unique dual-slot accessor signature selects the function layout");
    check(SelectSpecialAbilityAccessMode(0, 1) ==
        SpecialAbilityAccessMode::SingleSlotOffset,
        "unique single-slot signature selects the pointer-offset layout");
    check(SelectSpecialAbilityAccessMode(0, 0) ==
        SpecialAbilityAccessMode::Unsupported,
        "missing layout signatures fail closed");
    check(SelectSpecialAbilityAccessMode(2, 0) ==
        SpecialAbilityAccessMode::Unsupported,
        "ambiguous dual-slot signatures fail closed");
    check(SelectSpecialAbilityAccessMode(0, 2) ==
        SpecialAbilityAccessMode::Unsupported,
        "ambiguous single-slot signatures fail closed");
    check(SelectSpecialAbilityAccessMode(1, 1) ==
        SpecialAbilityAccessMode::Unsupported,
        "conflicting layout signatures fail closed");

    double value = -1.0;
    check(SpecialAbilityMeterReader::Normalize(0.0f, 100.0f, value) && value == 0.0,
        "empty ability meter normalizes to zero");
    check(SpecialAbilityMeterReader::Normalize(40.0f, 100.0f, value) &&
        std::abs(value - 0.4) < 0.000001,
        "partial ability meter normalizes against its runtime maximum");
    check(SpecialAbilityMeterReader::Normalize(150.0f, 100.0f, value) && value == 1.0,
        "meter values above maximum are clamped to full");
    check(!SpecialAbilityMeterReader::Normalize(10.0f, 0.0f, value),
        "zero maximum is rejected");
    check(!SpecialAbilityMeterReader::Normalize(-1.0f, 100.0f, value),
        "negative remaining value is rejected");
    check(!SpecialAbilityMeterReader::Normalize(
        std::numeric_limits<float>::quiet_NaN(), 100.0f, value),
        "NaN remaining value is rejected");
    check(!SpecialAbilityMeterReader::Normalize(
        10.0f, std::numeric_limits<float>::infinity(), value),
        "infinite maximum is rejected");

    if (failures != 0)
    {
        std::cerr << failures << " special-ability meter test(s) failed.\n";
        return 1;
    }

    std::cout << "All special-ability meter tests passed.\n";
    return 0;
}
