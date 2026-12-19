#include <array>
#include <cstdint>
#include <optional>
#include "decoder.hpp"

#define MPH_TO_KMH 1.609

std::optional<TurnSignals> decode_turn_signals(const Frame &f)
{
    if (f.id != 0x188)
        return std::nullopt;

    if (f.len < 1)
        return std::nullopt;

    return TurnSignals{((f.data.at(0) & 0x01) == 0x01), ((f.data.at(0) & 0x02) == 0x02)};
}

std::optional<DoorStates> decode_doors(const Frame &f)
{
    if (f.id != 0x19B)
        return std::nullopt;

    if (f.len < 3)
        return std::nullopt;

    return DoorStates{((f.data.at(2) & 0x01) == 0x01), ((f.data.at(2) & 0x02) == 0x02),
                      ((f.data.at(2) & 0x04) == 0x04), ((f.data.at(2) & 0x08) == 0x08)};
}

std::optional<double> decode_speed_kmh(const Frame &f)
{
    if (f.id != 0x244)
        return std::nullopt;

    if (f.len < 4)
        return std::nullopt;

    return f.data.at(3) * 1.78 * MPH_TO_KMH;
}
