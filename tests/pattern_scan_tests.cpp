#include "gt4sr/pattern_scan.hpp"
#include "gt4sr/build_identity.hpp"

#include <cstdint>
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
    using namespace gt4sr::runtime;

    const std::uint8_t image[] = {
        0x00, 0xDE, 0xAD, 0xBE, 0xEF, 0x01,
        0xDE, 0x44, 0xBE, 0xEF, 0x00
    };

    const std::uint8_t exactBytes[] = { 0xDE, 0xAD, 0xBE, 0xEF };
    const auto exact = ScanPattern(
        image, sizeof(image), { exactBytes, "xxxx", sizeof(exactBytes) });
    Check(exact.valid, "well-formed exact pattern is accepted");
    Check(exact.IsUnique(), "unique exact pattern is identified");
    Check(exact.firstOffset == 1, "unique pattern offset is reported");

    const std::uint8_t wildcardBytes[] = { 0xDE, 0x00, 0xBE };
    const auto wildcard = ScanPattern(
        image, sizeof(image), { wildcardBytes, "x?x", sizeof(wildcardBytes) });
    Check(wildcard.valid, "wildcard pattern is accepted");
    Check(wildcard.matchCount == 2, "wildcard scan counts all matches");
    Check(!wildcard.IsUnique(), "ambiguous wildcard pattern is rejected as unique");
    Check(wildcard.firstOffset == 1, "first wildcard match offset is reported");

    const std::uint8_t missingBytes[] = { 0xFA, 0xCE };
    const auto missing = ScanPattern(
        image, sizeof(image), { missingBytes, "xx", sizeof(missingBytes) });
    Check(missing.valid, "well-formed missing pattern remains a valid scan");
    Check(missing.matchCount == 0, "missing pattern reports zero matches");
    Check(missing.firstOffset == PatternScanResult::NoMatch,
        "missing pattern has no first offset");
    Check(!missing.IsUnique(), "missing pattern is not unique");

    const std::uint8_t repeatedByte[] = { 0xBE };
    const auto repeated = ScanPattern(
        image, sizeof(image), { repeatedByte, "x", sizeof(repeatedByte) });
    Check(repeated.matchCount == 2, "single-byte duplicates are counted");

    const auto invalidMask = ScanPattern(
        image, sizeof(image), { exactBytes, "xzxx", sizeof(exactBytes) });
    Check(!invalidMask.valid, "unknown mask character is rejected");

    const auto shortMask = ScanPattern(
        image, sizeof(image), { exactBytes, "x", sizeof(exactBytes) });
    Check(!shortMask.valid, "mask shorter than pattern is rejected");

    const auto longMask = ScanPattern(
        image, sizeof(image), { exactBytes, "xxxxx", sizeof(exactBytes) });
    Check(!longMask.valid, "mask longer than pattern is rejected");

    const auto emptyPattern = ScanPattern(image, sizeof(image), { exactBytes, "xxxx", 0 });
    Check(!emptyPattern.valid, "empty pattern is rejected");

    const auto nullData = ScanPattern(nullptr, sizeof(image),
        { exactBytes, "xxxx", sizeof(exactBytes) });
    Check(!nullData.valid, "null scan data is rejected");

    const auto nullPattern = ScanPattern(image, sizeof(image),
        { nullptr, "xxxx", sizeof(exactBytes) });
    Check(!nullPattern.valid, "null pattern bytes are rejected");

    const auto shortData = ScanPattern(image, 2,
        { exactBytes, "xxxx", sizeof(exactBytes) });
    Check(shortData.valid && shortData.matchCount == 0,
        "valid pattern against short data reports no matches");

    PeSectionView textSection{};
    Check(ReadMainModuleSection(".text", textSection),
        "current test process text section is readable");
    if (textSection.data != nullptr && textSection.size != 0)
    {
        const std::uint8_t firstByte[] = { textSection.data[0] };
        const auto mainTextScan = ScanMainModuleSection(".text", { firstByte, "x", 1 });
        Check(mainTextScan.valid && mainTextScan.matchCount >= 1,
            "main executable .text section is scanned");
    }

    const std::uint8_t anyByte[] = { 0x00 };
    Check(!ScanMainModuleSection(".rdata", { anyByte, "x", 1 }).valid,
        "non-code section is refused for signature scanning");

    if (failures != 0)
    {
        std::cerr << failures << " pattern scan test(s) failed.\n";
        return 1;
    }

    std::cout << "All pattern scan tests passed.\n";
    return 0;
}
