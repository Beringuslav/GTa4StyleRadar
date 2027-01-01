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
        std::int32_t alpha = -1;
        std::int32_t rotation = 0;
        std::int32_t displayId = -1;
        std::int32_t type = -1;
        ScriptHookVApi::Vector3 worldPosition{};
        bool worldPositionValid = false;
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

    struct BlipSnapshot
    {
        BlipSnapshotStatus status = BlipSnapshotStatus::NotAttempted;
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

    // Enumerates every sprite ID exposed by the currently loaded minimap GFX
    // catalog. The catalog count is read from the live movie, not hardcoded.
    // The total is cross-checked against GET_NUMBER_OF_ACTIVE_BLIPS.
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
