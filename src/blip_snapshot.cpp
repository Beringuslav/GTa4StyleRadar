#include "gt4sr/blip_snapshot.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace gt4sr::runtime
{
    namespace
    {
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

        bool IsFinitePosition(const ScriptHookVApi::Vector3& position) noexcept
        {
            return std::isfinite(position.x) &&
                std::isfinite(position.y) &&
                std::isfinite(position.z);
        }

        BlipSnapshotEntry ReadBlip(
            const ScriptHookVApi& api,
            std::int32_t handle) noexcept
        {
            BlipSnapshotEntry entry{};
            entry.handle = handle;
            const std::uint64_t nativeHandle = static_cast<std::uint32_t>(handle);

            entry.spriteId = static_cast<std::int32_t>(
                api.Invoke(kGetBlipSprite, { nativeHandle }));
            entry.colourId = static_cast<std::int32_t>(
                api.Invoke(kGetBlipColour, { nativeHandle }));
            entry.alpha = static_cast<std::int32_t>(
                api.Invoke(kGetBlipAlpha, { nativeHandle }));
            entry.rotation = static_cast<std::int32_t>(
                api.Invoke(kGetBlipRotation, { nativeHandle }));
            entry.displayId = static_cast<std::int32_t>(
                api.Invoke(kGetBlipInfoIdDisplay, { nativeHandle }));
            entry.type = static_cast<std::int32_t>(
                api.Invoke(kGetBlipInfoIdType, { nativeHandle }));
            entry.worldPosition = api.InvokeVector3(
                kGetBlipInfoIdCoord, { nativeHandle });
            entry.worldPositionValid = IsFinitePosition(entry.worldPosition);
            return entry;
        }
    }

    const char* BlipSnapshotStatusName(BlipSnapshotStatus status) noexcept
    {
        switch (status)
        {
        case BlipSnapshotStatus::NotAttempted: return "not_attempted";
        case BlipSnapshotStatus::Ready: return "ready";
        case BlipSnapshotStatus::ScriptHookVUnavailable: return "scripthookv_unavailable";
        case BlipSnapshotStatus::InvalidSpriteId: return "invalid_sprite_id";
        case BlipSnapshotStatus::EnumerationIncomplete: return "enumeration_incomplete";
        default: return "unknown";
        }
    }

    bool CollectBlipsForSprite(
        const ScriptHookVApi& api,
        std::int32_t spriteId,
        BlipSnapshot& snapshot) noexcept
    {
        snapshot = {};
        snapshot.requestedSpriteId = spriteId;
        if (!api.IsComplete())
        {
            snapshot.status = BlipSnapshotStatus::ScriptHookVUnavailable;
            return false;
        }
        if (spriteId < 0)
        {
            snapshot.status = BlipSnapshotStatus::InvalidSpriteId;
            return false;
        }

        try
        {
            std::int32_t handle = static_cast<std::int32_t>(
                api.Invoke(kGetFirstBlipInfoId, {
                    static_cast<std::uint32_t>(spriteId) }));

            while (handle != 0)
            {
                if (api.Invoke(kDoesBlipExist, {
                    static_cast<std::uint32_t>(handle) }) == 0)
                {
                    snapshot.status = BlipSnapshotStatus::EnumerationIncomplete;
                    return false;
                }

                const auto duplicate = std::find_if(
                    snapshot.entries.begin(), snapshot.entries.end(),
                    [handle](const BlipSnapshotEntry& entry)
                    {
                        return entry.handle == handle;
                    });
                if (duplicate != snapshot.entries.end())
                {
                    snapshot.status = BlipSnapshotStatus::EnumerationIncomplete;
                    return false;
                }

                BlipSnapshotEntry entry = ReadBlip(api, handle);
                if (entry.spriteId != spriteId)
                {
                    snapshot.status = BlipSnapshotStatus::EnumerationIncomplete;
                    return false;
                }
                snapshot.entries.push_back(entry);
                handle = static_cast<std::int32_t>(
                    api.Invoke(kGetNextBlipInfoId, {
                        static_cast<std::uint32_t>(spriteId) }));
            }

            snapshot.status = BlipSnapshotStatus::Ready;
            return true;
        }
        catch (...)
        {
            snapshot.status = BlipSnapshotStatus::EnumerationIncomplete;
            return false;
        }
    }
}
