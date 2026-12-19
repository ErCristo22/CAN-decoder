#include "decoder.hpp"
#include <gtest/gtest.h>
#include <array>
#include <cstdint>

namespace
{
    // Build a frame with the given ID, length and first bytes.
    Frame make(uint32_t id, uint8_t len, std::array<uint8_t, 8> data = {})
    {
        return Frame{id, len, data};
    }
} // namespace

// ---------------------------------------------------------------- turn signals

TEST(TurnSignals, AllOff)
{
    auto t = decode_turn_signals(make(0x188, 1, {0x00}));
    ASSERT_TRUE(t.has_value());
    EXPECT_FALSE(t->left);
    EXPECT_FALSE(t->right);
}

TEST(TurnSignals, LeftOnly)
{
    auto t = decode_turn_signals(make(0x188, 1, {0x01}));
    ASSERT_TRUE(t.has_value());
    EXPECT_TRUE(t->left);
    EXPECT_FALSE(t->right);
}

TEST(TurnSignals, RightOnly)
{
    auto t = decode_turn_signals(make(0x188, 1, {0x02}));
    ASSERT_TRUE(t.has_value());
    EXPECT_FALSE(t->left);
    EXPECT_TRUE(t->right);
}

TEST(TurnSignals, BothOn)
{
    auto t = decode_turn_signals(make(0x188, 1, {0x03}));
    ASSERT_TRUE(t.has_value());
    EXPECT_TRUE(t->left);
    EXPECT_TRUE(t->right);
}

TEST(TurnSignals, OtherBitsAreIgnored)
{
    auto t = decode_turn_signals(make(0x188, 4, {0xFC}));
    ASSERT_TRUE(t.has_value());
    EXPECT_FALSE(t->left);
    EXPECT_FALSE(t->right);
}

TEST(TurnSignals, OtherBitsDoNotHideRealOnes)
{
    auto t = decode_turn_signals(make(0x188, 4, {0xFF}));
    ASSERT_TRUE(t.has_value());
    EXPECT_TRUE(t->left);
    EXPECT_TRUE(t->right);
}

TEST(TurnSignals, LaterBytesDoNotMatter)
{
    auto t = decode_turn_signals(make(0x188, 4, {0x01, 0xFF, 0xFF, 0xFF}));
    ASSERT_TRUE(t.has_value());
    EXPECT_TRUE(t->left);
    EXPECT_FALSE(t->right);
}

TEST(TurnSignals, WrongIdGivesNothing)
{
    EXPECT_FALSE(decode_turn_signals(make(0x244, 4, {0x03})).has_value());
    EXPECT_FALSE(decode_turn_signals(make(0x19B, 4, {0x03})).has_value());
    EXPECT_FALSE(decode_turn_signals(make(0x000, 4, {0x03})).has_value());
}

TEST(TurnSignals, NearbyIdsAreRejected)
{
    EXPECT_FALSE(decode_turn_signals(make(0x187, 4, {0x03})).has_value());
    EXPECT_FALSE(decode_turn_signals(make(0x189, 4, {0x03})).has_value());
}

TEST(TurnSignals, EmptyFrameGivesNothing)
{
    // data[0] holds 0x03, but len = 0 means it is not part of the message
    EXPECT_FALSE(decode_turn_signals(make(0x188, 0, {0x03})).has_value());
}

TEST(TurnSignals, MinimumLengthIsOneByte)
{
    EXPECT_TRUE(decode_turn_signals(make(0x188, 1, {0x01})).has_value());
}

// ----------------------------------------------------------------------- doors

TEST(Doors, AllUnlocked)
{
    auto d = decode_doors(make(0x19B, 6, {0, 0, 0x00}));
    ASSERT_TRUE(d.has_value());
    EXPECT_FALSE(d->frontLeft);
    EXPECT_FALSE(d->frontRight);
    EXPECT_FALSE(d->rearLeft);
    EXPECT_FALSE(d->rearRight);
}

TEST(Doors, AllLocked)
{
    auto d = decode_doors(make(0x19B, 6, {0, 0, 0x0F}));
    ASSERT_TRUE(d.has_value());
    EXPECT_TRUE(d->frontLeft);
    EXPECT_TRUE(d->frontRight);
    EXPECT_TRUE(d->rearLeft);
    EXPECT_TRUE(d->rearRight);
}

TEST(Doors, OnlyFrontLeft)
{
    auto d = decode_doors(make(0x19B, 6, {0, 0, 0x01}));
    ASSERT_TRUE(d.has_value());
    EXPECT_TRUE(d->frontLeft);
    EXPECT_FALSE(d->frontRight);
    EXPECT_FALSE(d->rearLeft);
    EXPECT_FALSE(d->rearRight);
}

TEST(Doors, OnlyFrontRight)
{
    auto d = decode_doors(make(0x19B, 6, {0, 0, 0x02}));
    ASSERT_TRUE(d.has_value());
    EXPECT_FALSE(d->frontLeft);
    EXPECT_TRUE(d->frontRight);
    EXPECT_FALSE(d->rearLeft);
    EXPECT_FALSE(d->rearRight);
}

TEST(Doors, OnlyRearLeft)
{
    auto d = decode_doors(make(0x19B, 6, {0, 0, 0x04}));
    ASSERT_TRUE(d.has_value());
    EXPECT_FALSE(d->frontLeft);
    EXPECT_FALSE(d->frontRight);
    EXPECT_TRUE(d->rearLeft);
    EXPECT_FALSE(d->rearRight);
}

TEST(Doors, OnlyRearRight)
{
    auto d = decode_doors(make(0x19B, 6, {0, 0, 0x08}));
    ASSERT_TRUE(d.has_value());
    EXPECT_FALSE(d->frontLeft);
    EXPECT_FALSE(d->frontRight);
    EXPECT_FALSE(d->rearLeft);
    EXPECT_TRUE(d->rearRight);
}

TEST(Doors, HighBitsAreIgnored)
{
    auto d = decode_doors(make(0x19B, 6, {0, 0, 0xF0}));
    ASSERT_TRUE(d.has_value());
    EXPECT_FALSE(d->frontLeft);
    EXPECT_FALSE(d->frontRight);
    EXPECT_FALSE(d->rearLeft);
    EXPECT_FALSE(d->rearRight);
}

TEST(Doors, HighBitsDoNotHideLowOnes)
{
    auto d = decode_doors(make(0x19B, 6, {0, 0, 0xF5}));
    ASSERT_TRUE(d.has_value());
    EXPECT_TRUE(d->frontLeft);
    EXPECT_FALSE(d->frontRight);
    EXPECT_TRUE(d->rearLeft);
    EXPECT_FALSE(d->rearRight);
}

TEST(Doors, EveryBitCombination)
{
    for (int mask = 0; mask < 16; ++mask)
    {
        SCOPED_TRACE("mask = " + std::to_string(mask));
        auto d = decode_doors(make(0x19B, 6, {0, 0, static_cast<uint8_t>(mask)}));
        ASSERT_TRUE(d.has_value());
        EXPECT_EQ(d->frontLeft, (mask & 0x01) != 0);
        EXPECT_EQ(d->frontRight, (mask & 0x02) != 0);
        EXPECT_EQ(d->rearLeft, (mask & 0x04) != 0);
        EXPECT_EQ(d->rearRight, (mask & 0x08) != 0);
    }
}

TEST(Doors, OtherBytesDoNotMatter)
{
    auto d = decode_doors(make(0x19B, 6, {0xFF, 0xFF, 0x02, 0xFF, 0xFF, 0xFF}));
    ASSERT_TRUE(d.has_value());
    EXPECT_FALSE(d->frontLeft);
    EXPECT_TRUE(d->frontRight);
    EXPECT_FALSE(d->rearLeft);
    EXPECT_FALSE(d->rearRight);
}

TEST(Doors, WrongIdGivesNothing)
{
    EXPECT_FALSE(decode_doors(make(0x188, 6, {0, 0, 0x0F})).has_value());
    EXPECT_FALSE(decode_doors(make(0x244, 6, {0, 0, 0x0F})).has_value());
    EXPECT_FALSE(decode_doors(make(0x19A, 6, {0, 0, 0x0F})).has_value());
}

TEST(Doors, TooShortGivesNothing)
{
    EXPECT_FALSE(decode_doors(make(0x19B, 0, {0, 0, 0x0F})).has_value());
    EXPECT_FALSE(decode_doors(make(0x19B, 1, {0, 0, 0x0F})).has_value());
    EXPECT_FALSE(decode_doors(make(0x19B, 2, {0, 0, 0x0F})).has_value());
}

TEST(Doors, MinimumLengthIsThreeBytes)
{
    EXPECT_TRUE(decode_doors(make(0x19B, 3, {0, 0, 0x0F})).has_value());
}

// ----------------------------------------------------------------------- speed

TEST(Speed, Zero)
{
    auto s = decode_speed_kmh(make(0x244, 5, {0, 0, 0, 0x00}));
    ASSERT_TRUE(s.has_value());
    EXPECT_NEAR(*s, 0.0, 0.01);
}

TEST(Speed, MidValue)
{
    // raw 16 -> 16 * 1.78 * 1.609 = 45.8 km/h
    auto s = decode_speed_kmh(make(0x244, 5, {0, 0, 0, 0x10}));
    ASSERT_TRUE(s.has_value());
    EXPECT_NEAR(*s, 45.8, 0.1);
}

TEST(Speed, MaxValue)
{
    // raw 56 -> 56 * 1.78 * 1.609 = 160.4 km/h
    auto s = decode_speed_kmh(make(0x244, 5, {0, 0, 0, 0x38}));
    ASSERT_TRUE(s.has_value());
    EXPECT_NEAR(*s, 160.4, 0.1);
}

TEST(Speed, OtherBytesDoNotMatter)
{
    auto a = decode_speed_kmh(make(0x244, 5, {0x00, 0x00, 0x00, 0x20, 0x00}));
    auto b = decode_speed_kmh(make(0x244, 5, {0xFF, 0xFF, 0xFF, 0x20, 0xFF}));
    ASSERT_TRUE(a.has_value());
    ASSERT_TRUE(b.has_value());
    EXPECT_DOUBLE_EQ(*a, *b);
}

TEST(Speed, IncreasesWithRawValue)
{
    double previous = -1.0;
    for (int raw = 0; raw <= 0x38; ++raw)
    {
        SCOPED_TRACE("raw = " + std::to_string(raw));
        auto s = decode_speed_kmh(make(0x244, 5, {0, 0, 0, static_cast<uint8_t>(raw)}));
        ASSERT_TRUE(s.has_value());
        EXPECT_GT(*s, previous);
        previous = *s;
    }
}

TEST(Speed, NeverNegative)
{
    for (int raw = 0; raw <= 0xFF; ++raw)
    {
        auto s = decode_speed_kmh(make(0x244, 5, {0, 0, 0, static_cast<uint8_t>(raw)}));
        ASSERT_TRUE(s.has_value());
        EXPECT_GE(*s, 0.0);
    }
}

TEST(Speed, WrongIdGivesNothing)
{
    EXPECT_FALSE(decode_speed_kmh(make(0x188, 5, {0, 0, 0, 0x38})).has_value());
    EXPECT_FALSE(decode_speed_kmh(make(0x19B, 5, {0, 0, 0, 0x38})).has_value());
    EXPECT_FALSE(decode_speed_kmh(make(0x243, 5, {0, 0, 0, 0x38})).has_value());
}

TEST(Speed, TooShortGivesNothing)
{
    EXPECT_FALSE(decode_speed_kmh(make(0x244, 0, {0, 0, 0, 0x38})).has_value());
    EXPECT_FALSE(decode_speed_kmh(make(0x244, 3, {0, 0, 0, 0x38})).has_value());
}

TEST(Speed, MinimumLengthIsFourBytes)
{
    EXPECT_TRUE(decode_speed_kmh(make(0x244, 4, {0, 0, 0, 0x10})).has_value());
}

// ------------------------------------------------------------ all decoders

TEST(AllDecoders, UnknownIdIsRejectedByEveryDecoder)
{
    Frame f = make(0x039, 8, {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF});
    EXPECT_FALSE(decode_turn_signals(f).has_value());
    EXPECT_FALSE(decode_doors(f).has_value());
    EXPECT_FALSE(decode_speed_kmh(f).has_value());
}

TEST(AllDecoders, OnlyTheMatchingDecoderAccepts)
{
    Frame f = make(0x188, 8, {0x01});
    EXPECT_TRUE(decode_turn_signals(f).has_value());
    EXPECT_FALSE(decode_doors(f).has_value());
    EXPECT_FALSE(decode_speed_kmh(f).has_value());
}

TEST(AllDecoders, EmptyFrameIsRejectedByEveryDecoder)
{
    for (uint32_t id : {0x188u, 0x19Bu, 0x244u})
    {
        Frame f = make(id, 0, {0xFF, 0xFF, 0xFF, 0xFF});
        EXPECT_FALSE(decode_turn_signals(f).has_value());
        EXPECT_FALSE(decode_doors(f).has_value());
        EXPECT_FALSE(decode_speed_kmh(f).has_value());
    }
}