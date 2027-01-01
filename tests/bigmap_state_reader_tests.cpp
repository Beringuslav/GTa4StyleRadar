#include "gt4sr/bigmap_state_reader.hpp"
#include "gt4sr/pattern_scan.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>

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
}

int main()
{
    using gt4sr::runtime::ResolveRipRelativeTarget;

    std::array<std::uint8_t, 16> instruction{};
    constexpr std::uintptr_t instructionAddress = 0x10000000u;
    constexpr std::int32_t positiveDisplacement = 0x1234;
    std::memcpy(instruction.data() + 7, &positiveDisplacement,
        sizeof(positiveDisplacement));
    std::uintptr_t target = 0;
    Check(ResolveRipRelativeTarget(instruction.data(), instruction.size(), 7,
        instructionAddress, target),
        "valid positive RIP-relative displacement resolves");
    Check(target == instructionAddress + 11 + positiveDisplacement,
        "positive RIP-relative target uses the address after the displacement");

    constexpr std::int32_t negativeDisplacement = -0x234;
    std::memcpy(instruction.data() + 7, &negativeDisplacement,
        sizeof(negativeDisplacement));
    Check(ResolveRipRelativeTarget(instruction.data(), instruction.size(), 7,
        instructionAddress, target),
        "valid negative RIP-relative displacement resolves");
    Check(target == instructionAddress + 11 - 0x234,
        "negative RIP-relative target is sign-extended correctly");

    Check(!ResolveRipRelativeTarget(instruction.data(), 10, 7,
        instructionAddress, target),
        "truncated displacement is rejected");
    Check(target == 0, "failed RIP-relative resolution clears the output address");
    Check(!ResolveRipRelativeTarget(nullptr, instruction.size(), 7,
        instructionAddress, target),
        "null instruction bytes are rejected");

    static constexpr std::uint8_t signatureBytes[] = {
        0x33, 0xC0, 0x0F, 0x57, 0xC0, 0x42, 0x0D
    };
    static constexpr gt4sr::runtime::BytePatternView signature{
        signatureBytes, "xxxxx?x", sizeof(signatureBytes)
    };
    std::array<std::uint8_t, 24> code{};
    std::memcpy(code.data() + 3, signatureBytes, sizeof(signatureBytes));
    const auto unique = gt4sr::runtime::ScanPattern(
        code.data(), code.size(), signature);
    Check(unique.IsUnique() && unique.firstOffset == 3,
        "expanded-radar signature matches while ignoring its wildcard byte");
    std::memcpy(code.data() + 14, signatureBytes, sizeof(signatureBytes));
    const auto ambiguous = gt4sr::runtime::ScanPattern(
        code.data(), code.size(), signature);
    Check(ambiguous.valid && ambiguous.matchCount == 2 && !ambiguous.IsUnique(),
        "multiple signature matches are rejected as ambiguous");

    if (failures != 0)
    {
        std::cerr << failures << " big-map state test(s) failed.\n";
        return 1;
    }
    std::cout << "All big-map state tests passed.\n";
    return 0;
}
