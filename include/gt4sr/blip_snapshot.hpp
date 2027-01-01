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
        InvalidActiveCount,
        EnumerationIncomplete
    };

    struct BlipSnapshot
    {
        BlipSnapshotStatus status = BlipSnapshotStatus::NotAttempted;
        std::int32_t reportedActiveCount = 0;
        std::vector<BlipSnapshotEntry> entries;

        bool IsComplete() const noexcept
        {
            return status == BlipSnapshotStatus::Ready &&
                entries.size() == static_cast<std::size_t>(reportedActiveCount);
        }
    };

    const char* BlipSnapshotStatusName(BlipSnapshotStatus status) noexcept;

    // Enumerates the game's complete active-blip iterator. This deliberately
    // does not iterate a hard-coded sprite list, so script-created/custom
    // sprites are not excluded by an incomplete sprite allowlist.
    bool CollectActiveBlips(
        const ScriptHookVApi& api,
        BlipSnapshot& snapshot) noexcept;
}
