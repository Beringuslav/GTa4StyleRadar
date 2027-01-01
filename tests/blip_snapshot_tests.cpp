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
    constexpr std::uint64_t kGetBlipInfoIdIterator = 0x186E5D252FA50E7DULL;
    constexpr std::uint64_t kGetFirstBlipInfoId = 0x1BEDE233E6CD2A1FULL;
    constexpr std::uint64_t kGetNextBlipInfoId = 0x14F96AA50D6FBEA7ULL;
    constexpr std::uint64_t kDoesBlipExist = 0xA6DB27D19ECBB7DAULL;
    constexpr std::uint64_t kGetBlipInfoIdCoord = 0xFA7C7F0AADF25D09ULL;
    constexpr std::uint64_t kGetBlipSprite = 0x1FC877464A04FC4FULL;
    constexpr std::uint64_t kGetBlipColour = 0xDF729E8D20CF7327ULL;
    constexpr std::uint64_t kGetBlipHudColour = 0x729B5F1EFBC0AAEEULL;
    constexpr std::uint64_t kGetBlipAlpha = 0x970F608F0EE6C885ULL;
    constexpr std::uint64_t kGetBlipRotation = 0x003E92BA477F9D7FULL;
    constexpr std::uint64_t kGetBlipInfoIdDisplay = 0x1E314167F701DC3BULL;
    constexpr std::uint64_t kGetBlipInfoIdType = 0xBE9B0959FFD0779BULL;
    constexpr std::uint64_t kGetBlipInfoIdEntityIndex = 0x4BA4E2553AFEDC2CULL;
    constexpr std::uint64_t kGetBlipInfoIdPickupIndex = 0x9B6786E4C03DD382ULL;
    constexpr std::uint64_t kIsBlipFlashing = 0xA5E41FD83AD6CEF0ULL;
    constexpr std::uint64_t kIsBlipOnMinimap = 0xE41CA53051197A27ULL;
    constexpr std::uint64_t kIsBlipShortRange = 0xDA5F8727EB75B926ULL;
    constexpr std::uint64_t kDoesBlipHaveGpsRoute = 0xDD2238F57B977751ULL;
    constexpr std::uint64_t kFormerIncorrectSetBlipColour = 0x03D7FB09E75D6B7EULL;

    struct MockBlip
    {
        std::int32_t handle, sprite, colour, hudColour, alpha, rotation;
        std::int32_t display, type, bucket, entityHandle, pickupHandle;
        ScriptHookVApi::Vector3 position;
    };
    const std::array<MockBlip, 3> kBlips{{
        { 101, 650, 5, 12, 255, 90, 2, 4, 0, 0, 0, { 123.5f, -456.25f, 32.0f } },
        { 202, 650, 42, 42, 160, 180, 4, 4, 0, 456, 0, { -10.0f, 20.0f, 5.0f } },
        { 303, 900, 99, 99, 100, 270, 8, 1, 1, 0, 789, { 5.0f, 6.0f, 7.0f } }
    }};
    std::uint64_t g_hash = 0;
    std::vector<std::uint64_t> g_arguments;
    std::array<std::uint64_t, 3> g_result{};
    int g_failures = 0, g_nextIndex = 0, g_blipCount = 3, g_reportedActiveCount = 3;
    int g_lastQueriedSprite = -1;
    int g_currentIterator = -1;
    constexpr std::int32_t kGlobalIteratorToken = 777777;
    int g_globalNextIndex = 0;
    int g_lastGlobalIterator = -1;
    bool g_forceSpriteDuplicate = false;
    bool g_forceGlobalDuplicate = false;
    bool g_forbiddenSetterHashSeen = false;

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
    std::int32_t NextForKey(std::int32_t key)
    {
        if (g_forceSpriteDuplicate && g_nextIndex > 0 && g_nextIndex <= g_blipCount)
            return kBlips[0].handle;
        while (g_nextIndex < g_blipCount)
        {
            const auto& blip = kBlips[static_cast<std::size_t>(g_nextIndex++)];
            if (blip.sprite == key) return blip.handle;
        }
        return 0;
    }
    std::int32_t NextGlobalBlip()
    {
        if (g_forceGlobalDuplicate && g_globalNextIndex > 0)
            return kBlips[0].handle;
        if (g_globalNextIndex < g_blipCount)
            return kBlips[static_cast<std::size_t>(g_globalNextIndex++)].handle;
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
        case kGetBlipInfoIdIterator: g_result[0] = kGlobalIteratorToken; break;
        case kGetFirstBlipInfoId:
            if (static_cast<std::int32_t>(arg) == kGlobalIteratorToken)
            {
                g_lastGlobalIterator = static_cast<int>(arg);
                g_globalNextIndex = 0;
                g_result[0] = NextGlobalBlip();
            }
            else
            {
                g_currentIterator = static_cast<int>(arg);
                g_lastQueriedSprite = g_currentIterator;
                g_nextIndex = 0;
                g_result[0] = NextForKey(g_currentIterator);
            }
            break;
        case kGetNextBlipInfoId:
            g_result[0] = static_cast<std::int32_t>(arg) == kGlobalIteratorToken
                ? NextGlobalBlip()
                : NextForKey(static_cast<int>(arg));
            break;
        case kDoesBlipExist: g_result[0] = FindBlip(static_cast<int>(arg)) ? 1 : 0; break;
        case kGetBlipSprite: g_result[0] = FindBlip(static_cast<int>(arg))->sprite; break;
        case kGetBlipColour: g_result[0] = FindBlip(static_cast<int>(arg))->colour; break;
        case kGetBlipHudColour: g_result[0] = FindBlip(static_cast<int>(arg))->hudColour; break;
        case kGetBlipAlpha: g_result[0] = FindBlip(static_cast<int>(arg))->alpha; break;
        case kGetBlipRotation: g_result[0] = FindBlip(static_cast<int>(arg))->rotation; break;
        case kGetBlipInfoIdDisplay: g_result[0] = FindBlip(static_cast<int>(arg))->display; break;
        case kGetBlipInfoIdType: g_result[0] = FindBlip(static_cast<int>(arg))->type; break;
        case kGetBlipInfoIdEntityIndex:
            g_result[0] = FindBlip(static_cast<int>(arg))->entityHandle;
            break;
        case kGetBlipInfoIdPickupIndex:
            g_result[0] = FindBlip(static_cast<int>(arg))->pickupHandle;
            break;
        case kIsBlipFlashing: g_result[0] = static_cast<int>(arg) == 202 ? 1 : 0; break;
        case kIsBlipOnMinimap: g_result[0] = static_cast<int>(arg) != 303 ? 1 : 0; break;
        case kIsBlipShortRange: g_result[0] = static_cast<int>(arg) == 303 ? 1 : 0; break;
        case kDoesBlipHaveGpsRoute: g_result[0] = static_cast<int>(arg) == 303 ? 1 : 0; break;
        case kFormerIncorrectSetBlipColour:
            g_forbiddenSetterHashSeen = true;
            g_result[0] = 0;
            break;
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
        "global enumeration rejects an incomplete API");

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
        "GET_BLIP_COLOUR values are preserved using the getter hash");
    Check(snapshot.entries[0].hudColourId == 12 && snapshot.entries[1].hudColourId == 42,
        "GET_BLIP_HUD_COLOUR palette values are preserved separately");
    Check(snapshot.entries[0].alpha == 255 && snapshot.entries[1].alpha == 160,
        "GET_BLIP_ALPHA values are preserved");
    Check(snapshot.entries[0].rotation == 90 && snapshot.entries[1].rotation == 180,
        "native blip rotations are preserved");
    Check(!snapshot.entries[0].scaleValid && !snapshot.entries[1].scaleValid,
        "scale remains explicitly unavailable until a verified read-only pool resolver exists");
    Check(snapshot.entries[0].displayId == 2 && snapshot.entries[1].displayId == 4,
        "native display modes are preserved");
    Check(snapshot.entries[0].type == 4 && snapshot.entries[1].type == 4,
        "native attachment types are preserved");
    Check(!snapshot.entries[0].isFlashing && snapshot.entries[1].isFlashing,
        "flashing state is captured without changing the blip");
    Check(snapshot.entries[0].isOnMinimap && snapshot.entries[1].isOnMinimap,
        "minimap visibility state is captured without filtering the per-sprite snapshot");
    Check(snapshot.entries[0].worldPositionValid &&
        std::fabs(snapshot.entries[0].worldPosition.x - 123.5f) < 0.001f &&
        std::fabs(snapshot.entries[0].worldPosition.y + 456.25f) < 0.001f &&
        std::fabs(snapshot.entries[0].worldPosition.z - 32.0f) < 0.001f,
        "Vector3 native results are decoded from contiguous return bytes");
    Check(!g_forbiddenSetterHashSeen,
        "snapshot collection never invokes SET_BLIP_COLOUR");

    g_blipCount = 3;
    g_reportedActiveCount = 3;
    Check(CollectAllBlips(api, 726, snapshot),
        "global blip-info iterator enumerates all active native blips");
    Check(snapshot.IsComplete() &&
        snapshot.enumerationMethod == BlipSnapshotEnumerationMethod::GlobalIterator &&
        snapshot.entries.size() == 3 && snapshot.expectedActiveBlipCount == 3,
        "global iterator snapshot is accepted only when it matches the active-blip count");
    Check(snapshot.entries[0].handle == 101 &&
        snapshot.entries[1].handle == 202 &&
        snapshot.entries[2].handle == 303,
        "global iterator preserves the native active-blip iteration order");
    Check(snapshot.entries[0].attachedEntityHandle == 0 &&
        snapshot.entries[1].attachedEntityHandle == 456 &&
        snapshot.entries[2].attachedPickupHandle == 789,
        "entity-attached and pickup-attached blip references are captured separately");
    Check(g_lastGlobalIterator == kGlobalIteratorToken,
        "global iterator token is passed unchanged to GET_FIRST/NEXT_BLIP_INFO_ID");
    Check(snapshot.entries[0].spriteIdInCatalog &&
        snapshot.entries[1].spriteIdInCatalog &&
        !snapshot.entries[2].spriteIdInCatalog &&
        snapshot.entries[2].spriteId == 900,
        "native blips outside the live GFX catalog are retained and flagged for unresolved symbol mapping");
    Check(snapshot.entries[0].isOnMinimap && !snapshot.entries[2].isOnMinimap,
        "minimap visibility state is captured without filtering the global snapshot");
    Check(snapshot.entries[2].isShortRange && snapshot.entries[2].hasGpsRoute,
        "short-range and GPS route state are preserved");

    Check(CollectAllBlips(api, 100, snapshot) &&
        snapshot.entries.size() == 3 &&
        !snapshot.entries[0].spriteIdInCatalog &&
        !snapshot.entries[2].spriteIdInCatalog,
        "a smaller movie catalog does not hide active custom sprite IDs");

    g_reportedActiveCount = 4;
    Check(!CollectAllBlips(api, 726, snapshot) &&
        snapshot.status == BlipSnapshotStatus::EnumerationIncomplete,
        "active-blip count mismatch is rejected");
    g_reportedActiveCount = 3;
    g_forceGlobalDuplicate = true;
    Check(!CollectAllBlips(api, 726, snapshot) &&
        snapshot.status == BlipSnapshotStatus::EnumerationIncomplete,
        "duplicate handles are rejected by the global iterator");
    g_forceGlobalDuplicate = false;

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
