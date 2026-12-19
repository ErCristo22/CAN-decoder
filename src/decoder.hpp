#pragma once
#include <array>
#include <cstdint>
#include <optional>

struct Frame
{
    uint32_t id;
    uint8_t len;
    std::array<uint8_t, 8> data;
};

struct TurnSignals
{
    bool left;
    bool right;
};

// true means that the door is locked
struct DoorStates
{
    bool frontLeft;
    bool frontRight;
    bool rearLeft;
    bool rearRight;
};

std::optional<TurnSignals> decode_turn_signals(const Frame &f);
std::optional<DoorStates> decode_doors(const Frame &f);
std::optional<double> decode_speed_kmh(const Frame &f);