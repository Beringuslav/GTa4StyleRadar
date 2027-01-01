#pragma once

#include "gt4sr/scripthookv_api.hpp"

#include <cstdint>
#include <vector>

namespace gt4sr::runtime
{
    struct BlipSnapshotEntry
    {
        std::int32_t handle = 0;
        std::int32_t spriteId = -1;
        std::int32_t colourId = -1;
        std::int32_t hudColourId = -1;
        std::int32_t alpha = -1;
        std::int32_t rotation = 0;
        // Placeholder only; no public GET_BLIP_SCALE native exists.
        // Consumers must check scaleValid before using this field.
        float scale = 1.0f;
        bool scaleValid = false;
        std::int32_t displayId = -1;
        std::int32_t type = -1;
        // Zero means no entity/pickup association for the corresponding native.
        std::int32_t attachedEntityHandle = 0;
        std::int32_t attachedPickupHandle = 0;
        ScriptHookVApi::Vector3 worldPosition{};
        bool worldPositionValid = false;
        bool spriteIdInCatalog = false;
        bool isFlashing = false;
        bool isOnMinimap = false;
        bool isShortRange = false;
        bool hasGpsRoute = false;
    };

    enum class BlipSnapshotStatus
    {
        NotAttempted,
        Ready,
        ScriptHookVUnavailable,
        InvalidSpriteId,
        InvalidSpriteCatalogCount,
        EnumerationIncomplete
    };

    enum class BlipSnapshotEnumerationMethod
    {
        None,
        GlobalIterator,
        SingleSprite
    };

    struct BlipSnapshot
    {
        BlipSnapshotStatus status = BlipSnapshotStatus::NotAttempted;
        BlipSnapshotEnumerationMethod enumerationMethod =
            BlipSnapshotEnumerationMethod::None;
        std::int32_t requestedSpriteId = -1;
        std::int32_t spriteCatalogCount = 0;
        std::int32_t expectedActiveBlipCount = -1;
        std::vector<BlipSnapshotEntry> entries;

        bool IsComplete() const noexcept
        {
            return status == BlipSnapshotStatus::Ready;
        }
    };

    const char* BlipSnapshotStatusName(BlipSnapshotStatus status) noexcept;
    const char* BlipSnapshotEnumerationMethodName(
        BlipSnapshotEnumerationMethod method) noexcept;

    // Enumerate all active native blip handles using the global blip-info
    // iterator token. The live minimap catalog only annotates sprite IDs that
    // have a known Scaleform symbol; it does not limit native enumeration.
    bool CollectAllBlips(
        const ScriptHookVApi& api,
        std::int32_t spriteCatalogCount,
        BlipSnapshot& snapshot) noexcept;

    // Enumerates active blips for one caller-supplied sprite ID.
    bool CollectBlipsForSprite(
        const ScriptHookVApi& api,
        std::int32_t spriteId,
        BlipSnapshot& snapshot) noexcept;
}
