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

    std::uint64_t g_hash = 0;
    std::vector<std::uint64_t> g_arguments;
    std::array<std::uint64_t, 3> g_result{};
    int g_failures = 0;
    int g_nextIndex = 0;

    void Check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++g_failures;
        }
    }

    void MockNativeInit(UINT64 hash)
    {
        g_hash = hash;
        g_arguments.clear();
        g_result = {};
    }

    void MockNativePush64(UINT64 value)
    {
        g_arguments.push_back(value);
    }

    std::uint64_t FloatBits(float value)
    {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &value, sizeof(bits));
        return bits;
    }

    PUINT64 MockNativeCall()
    {
        const std::uint64_t arg = g_arguments.empty() ? 0 : g_arguments[0];
        switch (g_hash)
        {
        case kGetFirstBlipInfoId:
            g_result[0] = arg == 650 ? 101 : 0;
            break;
        case kGetNextBlipInfoId:
            g_result[0] = arg == 650 ? (g_nextIndex++ == 0 ? 202 : 0) : 0;
            break;
        case kDoesBlipExist:
            g_result[0] = (arg == 101 || arg == 202) ? 1 : 0;
            break;
        case kGetBlipSprite:
            g_result[0] = arg == 101 ? 8 : 650;
            break;
        case kGetBlipColour:
            g_result[0] = arg == 101 ? 5 : 42;
            break;
        case kGetBlipAlpha:
            g_result[0] = arg == 101 ? 255 : 160;
            break;
        case kGetBlipRotation:
            g_result[0] = arg == 101 ? 90 : 180;
            break;
        case kGetBlipInfoIdDisplay:
            g_result[0] = arg == 101 ? 2 : 4;
            break;
        case kGetBlipInfoIdType:
            g_result[0] = 4;
            break;
        case kGetBlipInfoIdCoord:
            if (arg == 101)
            {
                g_result[0] = FloatBits(123.5f);
                g_result[1] = FloatBits(-456.25f);
                g_result[2] = FloatBits(32.0f);
            }
            else
            {
                g_result[0] = FloatBits(-10.0f);
                g_result[1] = FloatBits(20.0f);
                g_result[2] = FloatBits(5.0f);
            }
            break;
        default:
            g_result[0] = 0;
            break;
        }
        return g_result.data();
    }
}

int main()
{
    ScriptHookVApi api{};
    BlipSnapshot snapshot{};

    Check(!CollectBlipsForSprite(api, 650, snapshot),
        "incomplete Script Hook V API is rejected");
    Check(snapshot.status == BlipSnapshotStatus::ScriptHookVUnavailable,
        "missing API is reported distinctly");

    api.nativeInit = &MockNativeInit;
    api.nativePush64 = &MockNativePush64;
    api.nativeCall = &MockNativeCall;
    api.scriptWait = +[](DWORD) {};
    api.scriptRegister = +[](HMODULE, ScriptHookVApi::ScriptMain) {};
    api.scriptUnregister = +[](HMODULE) {};

    g_nextIndex = 0;
    Check(CollectBlipsForSprite(api, 650, snapshot),
        "all active blips for an arbitrary sprite ID are collected");
    Check(snapshot.IsComplete(),
        "snapshot count matches the game's active-blip count");
    Check(snapshot.requestedSpriteId == 650 && snapshot.entries.size() == 2,
        "requested mod-selected sprite ID is retained without a fixed allowlist");
    Check(snapshot.entries[0].handle == 101 &&
        snapshot.entries[1].handle == 202,
        "per-sprite native iterator order is preserved");
    Check(snapshot.entries[0].spriteId == 650 &&
        snapshot.entries[1].spriteId == 650,
        "returned sprite IDs are verified against the arbitrary requested sprite");
    Check(snapshot.entries[0].colourId == 5 &&
        snapshot.entries[1].colourId == 42,
        "native blip colours are preserved");
    Check(snapshot.entries[0].alpha == 255 &&
        snapshot.entries[1].alpha == 160,
        "native blip alpha values are preserved");
    Check(snapshot.entries[0].rotation == 90 &&
        snapshot.entries[1].rotation == 180,
        "native blip rotations are preserved");
    Check(snapshot.entries[0].displayId == 2 &&
        snapshot.entries[1].displayId == 4,
        "native display modes are preserved");
    Check(snapshot.entries[0].type == 4 &&
        snapshot.entries[1].type == 4,
        "native blip attachment types are preserved");
    Check(snapshot.entries[0].worldPositionValid &&
        std::fabs(snapshot.entries[0].worldPosition.x - 123.5f) < 0.001f &&
        std::fabs(snapshot.entries[0].worldPosition.y + 456.25f) < 0.001f &&
        std::fabs(snapshot.entries[0].worldPosition.z - 32.0f) < 0.001f,
        "Vector3 native results are decoded correctly");

    Check(snapshot.entries.size() == 2 &&
        snapshot.entries[0].spriteId == 650 &&
        snapshot.entries[1].spriteId == 650,
        "the query does not restrict custom blips to a built-in sprite list");

    if (g_failures != 0)
    {
        std::cerr << g_failures << " blip snapshot test(s) failed.\n";
        return 1;
    }

    std::cout << "All blip snapshot tests passed.\n";
    return 0;
}
