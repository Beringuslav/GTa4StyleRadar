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
        constexpr std::uint64_t kGetStandardBlipEnumId = 0x4A9923385BDB9DADULL;
        constexpr std::uint64_t kGetWaypointBlipEnumId = 0x186E5D252FA50E7DULL;
        constexpr std::uint64_t kGetNumberOfActiveBlips = 0x9A3FF3DE163034E8ULL;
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

        bool CollectBucket(
            const ScriptHookVApi& api,
            std::int32_t bucketId,
            std::int32_t expectedCount,
            std::int32_t spriteCatalogCount,
            std::unordered_set<std::int32_t>& seenHandles,
            std::vector<BlipSnapshotEntry>& entries)
        {
            std::int32_t handle = static_cast<std::int32_t>(
                api.Invoke(kGetFirstBlipInfoId, {
                    static_cast<std::uint32_t>(bucketId) }));

            while (handle != 0)
            {
                if (!BlipExists(api, handle) ||
                    !seenHandles.insert(handle).second)
                {
                    return false;
                }

                BlipSnapshotEntry entry = ReadBlip(
                    api, handle, spriteCatalogCount);
                if (entry.spriteId < 0)
                {
                    return false;
                }
                entries.push_back(entry);
                if (entries.size() > static_cast<std::size_t>(expectedCount))
                {
                    return false;
                }

                handle = static_cast<std::int32_t>(
                    api.Invoke(kGetNextBlipInfoId, {
                        static_cast<std::uint32_t>(bucketId) }));
            }
            return true;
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
        case BlipSnapshotEnumerationMethod::StandardAndWaypointBuckets:
            return "standard_waypoint_buckets";
        case BlipSnapshotEnumerationMethod::SpriteCatalogSweep:
            return "live_sprite_catalog_sweep";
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

            // The game exposes two native iterator buckets: ordinary blips
            // and the user waypoint. Try these first so enumeration cost is
            // proportional to active blips rather than the whole sprite list.
            const auto standardBucket = static_cast<std::int32_t>(
                api.Invoke(kGetStandardBlipEnumId, {}));
            const auto waypointBucket = static_cast<std::int32_t>(
                api.Invoke(kGetWaypointBlipEnumId, {}));

            std::unordered_set<std::int32_t> seenHandles;
            std::vector<BlipSnapshotEntry> bucketEntries;
            bucketEntries.reserve(static_cast<std::size_t>(activeCount));
            const bool standardComplete = CollectBucket(
                api, standardBucket, activeCount, spriteCatalogCount,
                seenHandles, bucketEntries);
            const bool waypointComplete = standardComplete && CollectBucket(
                api, waypointBucket, activeCount, spriteCatalogCount,
                seenHandles, bucketEntries);

            if (standardComplete && waypointComplete &&
                bucketEntries.size() == static_cast<std::size_t>(activeCount))
            {
                snapshot.entries = std::move(bucketEntries);
                snapshot.enumerationMethod =
                    BlipSnapshotEnumerationMethod::StandardAndWaypointBuckets;
                snapshot.status = BlipSnapshotStatus::Ready;
                return true;
            }

            // Fail closed on partial bucket enumeration, then use the live
            // minimap's own ordered sprite catalog as a non-whitelist fallback.
            snapshot.entries.clear();
            snapshot.entries.reserve(static_cast<std::size_t>(activeCount));
            seenHandles.clear();
            for (std::int32_t spriteId = 0;
                spriteId < spriteCatalogCount; ++spriteId)
            {
                BlipSnapshot perSprite{};
                if (!CollectBlipsForSprite(api, spriteId, perSprite))
                {
                    snapshot.status = BlipSnapshotStatus::EnumerationIncomplete;
                    return false;
                }

                for (const BlipSnapshotEntry& entry : perSprite.entries)
                {
                    if (!seenHandles.insert(entry.handle).second)
                    {
                        snapshot.status = BlipSnapshotStatus::EnumerationIncomplete;
                        return false;
                    }
                    BlipSnapshotEntry catalogEntry = entry;
                    catalogEntry.spriteIdInCatalog = true;
                    snapshot.entries.push_back(catalogEntry);
                    if (snapshot.entries.size() >
                        static_cast<std::size_t>(activeCount))
                    {
                        snapshot.status = BlipSnapshotStatus::EnumerationIncomplete;
                        return false;
                    }
                }
            }

            if (snapshot.entries.size() !=
                static_cast<std::size_t>(activeCount))
            {
                snapshot.status = BlipSnapshotStatus::EnumerationIncomplete;
                return false;
            }

            snapshot.enumerationMethod =
                BlipSnapshotEnumerationMethod::SpriteCatalogSweep;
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
