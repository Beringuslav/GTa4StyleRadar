#pragma once

#include <cstddef>
#include <cstdint>

namespace gt4sr::runtime
{
    struct BlipPoolLayout
    {
        std::uintptr_t poolPointerStorageAddress = 0;
        std::uintptr_t capacityStorageAddress = 0;
        bool valid = false;
    };

    enum class BlipPoolReaderStatus
    {
        NotAttempted,
        MainTextUnavailable,
        PoolSignatureMissing,
        PoolSignatureAmbiguous,
        CapacitySignatureMissing,
        CapacitySignatureAmbiguous,
        RelativeTargetInvalid,
        ConflictingTargets,
        PoolPointerReadFailed,
        CapacityReadFailed,
        PoolPointerInvalid,
        CapacityInvalid,
        SlotOutOfRange,
        SlotUnavailable,
        GenerationMismatch,
        BlipFieldsReadFailed,
        Ready
    };

    struct BlipPoolValues
    {
        float scaleX = 0.0f;
        float scaleY = 0.0f;
        std::uint8_t priority = 0;
        bool scaleValid = false;
        bool priorityValid = false;
    };

    const char* BlipPoolReaderStatusName(BlipPoolReaderStatus status) noexcept;

    // Resolves the two RIP-relative global storage locations from unique
    // executable signatures. The signatures are adapted from the public
    // ScriptHookVDotNet NativeMemory implementation. No memory is modified.
    bool ResolveBlipPoolLayout(
        const std::uint8_t* text,
        std::size_t textSize,
        std::uintptr_t textBase,
        BlipPoolLayout& layout,
        BlipPoolReaderStatus& status) noexcept;

    bool SelectBlipPriorityOffset(
        std::uint16_t major,
        std::uint16_t minor,
        std::uint16_t build,
        std::uint16_t revision,
        std::size_t& offset) noexcept;

    bool SelectBlipScaleYOffset(
        std::uint16_t major,
        std::uint16_t minor,
        std::uint16_t build,
        std::uint16_t revision,
        std::size_t& offset) noexcept;

    // Reads a handle-validated entry from the game's radar blip pool.
    // All reads are guarded by VirtualQuery and ReadProcessMemory; failure
    // leaves values invalid and never falls back to guessed values.
    class BlipPoolReader
    {
    public:
        bool Read(std::int32_t handle, BlipPoolValues& values) noexcept;
        BlipPoolReaderStatus GetStatus() const noexcept { return status_; }

    private:
        bool Initialize() noexcept;

        BlipPoolLayout layout_{};
        std::size_t priorityOffset_ = 0;
        std::size_t scaleYOffset_ = 0x50;
        bool initialized_ = false;
        BlipPoolReaderStatus status_ = BlipPoolReaderStatus::NotAttempted;
    };
}
