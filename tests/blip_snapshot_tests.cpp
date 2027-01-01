#include "gt4sr/blip_snapshot.hpp"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

namespace
{
    using namespace gt4sr::runtime;
    constexpr std::uint64_t kGetNumberOfActiveBlips = 0x9A3FF3DE163034E8ULL;
    constexpr std::uint64_t kGetFirstBlipInfoId = 0x1BEDE233E6CD2A1FULL;
    constexpr std::uint64_t kGetNextBlipInfoId = 0x14F96AA50D6FBEA7ULL;
    constexpr std::uint64_t kDoesBlipExist = 0xA6DB27D19ECBB7DAULL;
    constexpr std::uint64_t kGetBlipInfoIdCoord = 0xFA7C7F0AADF25D09ULL;
    constexpr std::uint64_t kGetBlipSprite = 0x1FC877464A04FC4FULL;
    constexpr std::uint64_t kGetBlipColour = 0x03D7FB09E75D6B7EULL;
    constexpr std::uint64_t kGetBlipAlpha = 0x45FF974EEE1C8734ULL;
    constexpr std::uint64_t kGetBlipRotation = 0x003E92BA477F9D7FULL;
    constexpr std::uint64_t kGetBlipInfoIdDisplay = 0x1E314167F701DC3BULL;
    constexpr std::uint64_t kGetBlipInfoIdType = 0xBE9B0959FFD0779BULL;

    struct MockBlip
    {
        std::int32_t handle, sprite, colour, alpha, rotation, display, type;
        ScriptHookVApi::Vector3 position;
    };
    const std::array<MockBlip, 3> kBlips{{
        { 101, 650, 5, 255, 90, 2, 4, { 123.5f, -456.25f, 32.0f } },
        { 202, 650, 42, 160, 180, 4, 4, { -10.0f, 20.0f, 5.0f } },
        { 303, 42, 99, 100, 270, 8, 1, { 5.0f, 6.0f, 7.0f } }
    }};
    std::uint64_t g_hash = 0;
    std::vector<std::uint64_t> g_arguments;
    std::array<std::uint64_t, 3> g_result{};
    int g_failures = 0, g_nextIndex = 0, g_blipCount = 3, g_reportedActiveCount = 3;
    bool g_forceDuplicate = false;
    int g_lastQueriedSprite = -1;

    void Check(bool condition, const char* message)
    {
        if (!condition) { std::cerr << "FAIL: " << message << '\n'; ++g_failures; }
    }
    const MockBlip* FindBlip(std::int32_t handle)
    {
        for (int i = 0; i < g_blipCount; ++i)
            if (kBlips[static_cast<std::size_t>(i)].handle == handle)
                return &kBlips[static_cast<std::size_t>(i)];
        return nullptr;
    }
    std::int32_t NextSpriteHandle(std::int32_t sprite)
    {
        while (g_nextIndex < g_blipCount)
        {
            const auto& blip = kBlips[static_cast<std::size_t>(g_nextIndex++)];
            if (blip.sprite == sprite) return blip.handle;
        }
        return 0;
    }
    void MockNativeInit(UINT64 hash) { g_hash = hash; g_arguments.clear(); g_result = {}; }
    void MockNativePush64(UINT64 value) { g_arguments.push_back(value); }
    PUINT64 MockNativeCall()
    {
        const std::uint64_t arg = g_arguments.empty() ? 0 : g_arguments[0];
        switch (g_hash)
        {
        case kGetNumberOfActiveBlips: g_result[0] = g_reportedActiveCount; break;
        case kGetFirstBlipInfoId:
            g_lastQueriedSprite = static_cast<int>(arg);
            g_nextIndex = 0;
            g_result[0] = NextSpriteHandle(g_lastQueriedSprite);
            break;
        case kGetNextBlipInfoId:
            if (g_forceDuplicate && g_nextIndex > 0 && g_nextIndex <= g_blipCount)
                g_result[0] = kBlips[0].handle;
            else
                g_result[0] = NextSpriteHandle(static_cast<int>(arg));
            break;
        case kDoesBlipExist: g_result[0] = FindBlip(static_cast<int>(arg)) ? 1 : 0; break;
        case kGetBlipSprite: g_result[0] = FindBlip(static_cast<int>(arg))->sprite; break;
        case kGetBlipColour: g_result[0] = FindBlip(static_cast<int>(arg))->colour; break;
        case kGetBlipAlpha: g_result[0] = FindBlip(static_cast<int>(arg))->alpha; break;
        case kGetBlipRotation: g_result[0] = FindBlip(static_cast<int>(arg))->rotation; break;
        case kGetBlipInfoIdDisplay: g_result[0] = FindBlip(static_cast<int>(arg))->display; break;
        case kGetBlipInfoIdType: g_result[0] = FindBlip(static_cast<int>(arg))->type; break;
        case kGetBlipInfoIdCoord:
            {
                const auto* blip = FindBlip(static_cast<int>(arg));
                std::memcpy(g_result.data(), &blip->position, sizeof(blip->position));
            }
            break;
        default: g_result[0] = 0; break;
        }
        return g_result.data();
    }
}

int main()
{
    ScriptHookVApi api{};
    BlipSnapshot snapshot{};
    Check(!CollectBlipsForSprite(api, 650, snapshot) &&
        snapshot.status == BlipSnapshotStatus::ScriptHookVUnavailable,
        "incomplete Script Hook V API is rejected");
    Check(!CollectAllBlips(api, 726, snapshot),
        "global sprite-catalog enumeration rejects an incomplete API");

    api.nativeInit = &MockNativeInit;
    api.nativePush64 = &MockNativePush64;
    api.nativeCall = &MockNativeCall;
    api.scriptWait = +[](DWORD) {};
    api.scriptRegister = +[](HMODULE, ScriptHookVApi::ScriptMain) {};
    api.scriptUnregister = +[](HMODULE) {};

    Check(CollectBlipsForSprite(api, 650, snapshot) &&
        snapshot.entries.size() == 2,
        "per-sprite enumeration collects all entries for an arbitrary sprite ID");
    Check(snapshot.entries[0].handle == 101 && snapshot.entries[1].handle == 202,
        "per-sprite native iterator order is preserved");
    Check(snapshot.entries[0].colourId == 5 && snapshot.entries[1].colourId == 42,
        "native blip colours are preserved");
    Check(snapshot.entries[0].alpha == 255 && snapshot.entries[1].alpha == 160,
        "native blip alpha values are preserved");
    Check(snapshot.entries[0].rotation == 90 && snapshot.entries[1].rotation == 180,
        "native blip rotations are preserved");
    Check(snapshot.entries[0].displayId == 2 && snapshot.entries[1].displayId == 4,
        "native display modes are preserved");
    Check(snapshot.entries[0].type == 4 && snapshot.entries[1].type == 4,
        "native attachment types are preserved");
    Check(snapshot.entries[0].worldPositionValid &&
        std::fabs(snapshot.entries[0].worldPosition.x - 123.5f) < 0.001f &&
        std::fabs(snapshot.entries[0].worldPosition.y + 456.25f) < 0.001f &&
        std::fabs(snapshot.entries[0].worldPosition.z - 32.0f) < 0.001f,
        "Vector3 native results are decoded from contiguous return bytes");

    g_reportedActiveCount = 3;
    g_blipCount = 3;
    g_forceDuplicate = false;
    Check(CollectAllBlips(api, 726, snapshot),
        "all active blips are found by sweeping the live sprite catalog");
    Check(snapshot.IsComplete() && snapshot.entries.size() == 3 &&
        snapshot.expectedActiveBlipCount == 3 && snapshot.spriteCatalogCount == 726,
        "global snapshot is accepted only when catalog sweep matches active count");
    Check(snapshot.entries[0].spriteId == 42 &&
        snapshot.entries[1].spriteId == 650 &&
        snapshot.entries[2].spriteId == 650,
        "catalog enumeration discovers multiple sprite IDs without a hardcoded whitelist");
    Check(g_lastQueriedSprite == 725,
        "the sweep reaches the final sprite ID reported by the runtime catalog");

    g_reportedActiveCount = 4;
    Check(!CollectAllBlips(api, 726, snapshot) &&
        snapshot.status == BlipSnapshotStatus::EnumerationIncomplete,
        "active-blip count mismatch is rejected");
    g_reportedActiveCount = 3;
    g_forceDuplicate = true;
    Check(!CollectAllBlips(api, 726, snapshot) &&
        snapshot.status == BlipSnapshotStatus::EnumerationIncomplete,
        "duplicate handles are rejected");
    g_forceDuplicate = false;
    g_blipCount = 0;
    g_reportedActiveCount = 0;
    Check(CollectAllBlips(api, 0, snapshot) && snapshot.entries.empty(),
        "empty catalog and empty active pool form a complete snapshot");
    Check(!CollectAllBlips(api, -1, snapshot) &&
        snapshot.status == BlipSnapshotStatus::InvalidSpriteCatalogCount,
        "negative runtime catalog counts are rejected");
    Check(!CollectAllBlips(api, 1'000'001, snapshot) &&
        snapshot.status == BlipSnapshotStatus::InvalidSpriteCatalogCount,
        "untrusted excessive catalog counts are bounded");

    if (g_failures != 0) { std::cerr << g_failures << " blip snapshot test(s) failed.\n"; return 1; }
    std::cout << "All blip snapshot tests passed.\n";
    return 0;
}
