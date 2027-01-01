#include "gt4sr/blip_snapshot.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_set>
#include <utility>

namespace gt4sr::runtime
{
    namespace
    {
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
        constexpr std::int32_t kMaximumSpriteCatalogCount = 1'000'000;

        bool IsFinitePosition(const ScriptHookVApi::Vector3& position) noexcept
        {
            return std::isfinite(position.x) &&
                std::isfinite(position.y) &&
                std::isfinite(position.z);
        }

        BlipSnapshotEntry ReadBlip(
            const ScriptHookVApi& api,
            std::int32_t handle,
            std::int32_t spriteCatalogCount) noexcept
        {
            BlipSnapshotEntry entry{};
            entry.handle = handle;
            const std::uint64_t nativeHandle = static_cast<std::uint32_t>(handle);

            entry.spriteId = static_cast<std::int32_t>(
                api.Invoke(kGetBlipSprite, { nativeHandle }));
            entry.colourId = static_cast<std::int32_t>(
                api.Invoke(kGetBlipColour, { nativeHandle }));
            entry.hudColourId = static_cast<std::int32_t>(
                api.Invoke(kGetBlipHudColour, { nativeHandle }));
            entry.alpha = static_cast<std::int32_t>(
                api.Invoke(kGetBlipAlpha, { nativeHandle }));
            entry.rotation = static_cast<std::int32_t>(
                api.Invoke(kGetBlipRotation, { nativeHandle }));
            entry.displayId = static_cast<std::int32_t>(
                api.Invoke(kGetBlipInfoIdDisplay, { nativeHandle }));
            entry.type = static_cast<std::int32_t>(
                api.Invoke(kGetBlipInfoIdType, { nativeHandle }));
            entry.attachedEntityHandle = static_cast<std::int32_t>(
                api.Invoke(kGetBlipInfoIdEntityIndex, { nativeHandle }));
            entry.attachedPickupHandle = static_cast<std::int32_t>(
                api.Invoke(kGetBlipInfoIdPickupIndex, { nativeHandle }));
            entry.worldPosition = api.InvokeVector3(
                kGetBlipInfoIdCoord, { nativeHandle });
            entry.worldPositionValid = IsFinitePosition(entry.worldPosition);
            entry.spriteIdInCatalog = entry.spriteId >= 0 &&
                entry.spriteId < spriteCatalogCount;
            entry.isFlashing = api.Invoke(kIsBlipFlashing, { nativeHandle }) != 0;
            entry.isOnMinimap = api.Invoke(kIsBlipOnMinimap, { nativeHandle }) != 0;
            entry.isShortRange = api.Invoke(kIsBlipShortRange, { nativeHandle }) != 0;
            entry.hasGpsRoute = api.Invoke(kDoesBlipHaveGpsRoute, { nativeHandle }) != 0;
            return entry;
        }

        bool BlipExists(const ScriptHookVApi& api, std::int32_t handle)
        {
            return api.Invoke(kDoesBlipExist, {
                static_cast<std::uint32_t>(handle) }) != 0;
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
        case BlipSnapshotStatus::InvalidSpriteCatalogCount: return "invalid_sprite_catalog_count";
        case BlipSnapshotStatus::EnumerationIncomplete: return "enumeration_incomplete";
        default: return "unknown";
        }
    }

    const char* BlipSnapshotEnumerationMethodName(
        BlipSnapshotEnumerationMethod method) noexcept
    {
        switch (method)
        {
        case BlipSnapshotEnumerationMethod::None: return "none";
        case BlipSnapshotEnumerationMethod::GlobalIterator:
            return "global_blip_info_iterator";
        case BlipSnapshotEnumerationMethod::SingleSprite:
            return "single_sprite";
        default: return "unknown";
        }
    }

    bool CollectAllBlips(
        const ScriptHookVApi& api,
        std::int32_t spriteCatalogCount,
        BlipSnapshot& snapshot) noexcept
    {
        snapshot = {};
        snapshot.spriteCatalogCount = spriteCatalogCount;
        if (!api.IsComplete())
        {
            snapshot.status = BlipSnapshotStatus::ScriptHookVUnavailable;
            return false;
        }
        if (spriteCatalogCount < 0 ||
            spriteCatalogCount > kMaximumSpriteCatalogCount)
        {
            snapshot.status = BlipSnapshotStatus::InvalidSpriteCatalogCount;
            return false;
        }

        try
        {
            const std::int32_t activeCount = static_cast<std::int32_t>(
                api.Invoke(kGetNumberOfActiveBlips, {}));
            if (activeCount < 0 || activeCount > 100'000)
            {
                snapshot.status = BlipSnapshotStatus::EnumerationIncomplete;
                return false;
            }
            snapshot.expectedActiveBlipCount = activeCount;
            snapshot.entries.reserve(static_cast<std::size_t>(activeCount));

            // This native was formerly named _GET_BLIP_INFO_ID_ITERATOR.
            // Its return value is the iterator token passed to GET_FIRST/NEXT;
            // it is not a sprite ID. Public native examples use this sequence
            // to walk all existing blips, including different attachment types.
            const std::int32_t iteratorToken = static_cast<std::int32_t>(
                api.Invoke(kGetBlipInfoIdIterator, {}));
            std::unordered_set<std::int32_t> seenHandles;
            std::int32_t handle = static_cast<std::int32_t>(
                api.Invoke(kGetFirstBlipInfoId, {
                    static_cast<std::uint32_t>(iteratorToken) }));

            while (handle != 0)
            {
                if (snapshot.entries.size() >=
                    static_cast<std::size_t>(activeCount))
                {
                    snapshot.status = BlipSnapshotStatus::EnumerationIncomplete;
                    return false;
                }
                if (!BlipExists(api, handle) || !seenHandles.insert(handle).second)
                {
                    snapshot.status = BlipSnapshotStatus::EnumerationIncomplete;
                    return false;
                }

                // The live GFX catalog annotates sprite-to-symbol coverage only.
                // A native blip whose sprite ID is outside that catalog is still
                // retained; its external/custom artwork resolution is separate.
                snapshot.entries.push_back(
                    ReadBlip(api, handle, spriteCatalogCount));
                handle = static_cast<std::int32_t>(
                    api.Invoke(kGetNextBlipInfoId, {
                        static_cast<std::uint32_t>(iteratorToken) }));
            }

            if (snapshot.entries.size() !=
                static_cast<std::size_t>(activeCount))
            {
                snapshot.status = BlipSnapshotStatus::EnumerationIncomplete;
                return false;
            }

            snapshot.enumerationMethod =
                BlipSnapshotEnumerationMethod::GlobalIterator;
            snapshot.status = BlipSnapshotStatus::Ready;
            return true;
        }
        catch (...)
        {
            snapshot.status = BlipSnapshotStatus::EnumerationIncomplete;
            return false;
        }
    }

    bool CollectBlipsForSprite(
        const ScriptHookVApi& api,
        std::int32_t spriteId,
        BlipSnapshot& snapshot) noexcept
    {
        snapshot = {};
        snapshot.requestedSpriteId = spriteId;
        snapshot.enumerationMethod = BlipSnapshotEnumerationMethod::SingleSprite;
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
                if (!BlipExists(api, handle))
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

                BlipSnapshotEntry entry = ReadBlip(api, handle, -1);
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
