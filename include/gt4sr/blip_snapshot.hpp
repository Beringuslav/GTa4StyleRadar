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
        EnumerationIncomplete
    };

    struct BlipSnapshot
    {
        BlipSnapshotStatus status = BlipSnapshotStatus::NotAttempted;
        std::int32_t requestedSpriteId = -1;
        std::int32_t iteratorId = -1;
        std::int32_t expectedActiveBlipCount = -1;
        std::vector<BlipSnapshotEntry> entries;

        bool IsComplete() const noexcept
        {
            return status == BlipSnapshotStatus::Ready;
        }
    };

    const char* BlipSnapshotStatusName(BlipSnapshotStatus status) noexcept;

    // Enumerates every active blip using the game's global blip iterator.
    // GET_WAYPOINT_BLIP_ENUM_ID is the current name for the former
    // _GET_BLIP_INFO_ID_ITERATOR native. The active-blip count is used as a
    // consistency bound so a truncated or looping enumeration is not accepted.
    bool CollectAllBlips(
        const ScriptHookVApi& api,
        BlipSnapshot& snapshot) noexcept;

    // Enumerates every active blip for one caller-supplied sprite ID.
    // This supports arbitrary IDs, including mod-selected IDs, but is not a
    // global pool enumerator. Callers must not infer total coverage from one
    // sprite query.
    bool CollectBlipsForSprite(
        const ScriptHookVApi& api,
        std::int32_t spriteId,
        BlipSnapshot& snapshot) noexcept;
}
