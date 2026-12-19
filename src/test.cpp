#include "decoder.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

static bool near(double a, double b) { return std::fabs(a - b) < 0.1; }

int main()
{
    // turn signals
    auto t = decode_turn_signals(Frame{0x188, 1, {0x03}});
    assert(t && t->left && t->right);

    t = decode_turn_signals(Frame{0x188, 1, {0x01}});
    assert(t && t->left && !t->right);

    t = decode_turn_signals(Frame{0x188, 4, {0xFC}});
    assert(t && !t->left && !t->right);

    assert(!decode_turn_signals(Frame{0x188, 0, {0x03}})); // too short
    assert(!decode_turn_signals(Frame{0x244, 4, {0x03}})); // wrong ID

    // doors (rename members to match your struct)
    auto d = decode_doors(Frame{0x19B, 6, {0, 0, 0x01}});
    assert(d && d->frontLeft && !d->frontRight && !d->rearLeft && !d->rearRight);

    assert(!decode_doors(Frame{0x19B, 2, {0, 0, 0x0F}})); // too short

    // speed
    auto s = decode_speed_kmh(Frame{0x244, 5, {0, 0, 0, 0x38}});
    assert(s && near(*s, 160.4));

    s = decode_speed_kmh(Frame{0x244, 5, {0, 0, 0, 0x00}});
    assert(s && near(*s, 0.0));

    assert(!decode_speed_kmh(Frame{0x244, 3, {0, 0, 0, 0x38}})); // too short

    std::cout << "All tests passed\n";
}