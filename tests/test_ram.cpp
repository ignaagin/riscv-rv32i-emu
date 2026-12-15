#include "rv32/ram.hpp"
#include <array>
#include <gtest/gtest.h>
#include <stdexcept>

// el que hizo esto es un hdp - fran tarta
TEST(RamTest, InitializesToZero) {
    rv32::Ram ram(64);
    EXPECT_EQ(ram.size(), 64u);
    EXPECT_EQ(ram.read8(0), 0x00);
    EXPECT_EQ(ram.read16(16), 0x0000);
    EXPECT_EQ(ram.read32(60), 0x00000000u);
}

TEST(RamTest, ReadWrite8) {
    rv32::Ram ram(16);
    ram.write8(5, 0xAB);
    EXPECT_EQ(ram.read8(5), 0xAB);
}

TEST(RamTest, LittleEndian16) {
    rv32::Ram ram(16);
    ram.write16(0, 0x1234);

    EXPECT_EQ(ram.read8(0), 0x34);
    EXPECT_EQ(ram.read8(1), 0x12);
    EXPECT_EQ(ram.read16(0), 0x1234);
}

TEST(RamTest, LittleEndian32) {
    rv32::Ram ram(16);
    ram.write32(4, 0xDEADBEEFu);

    EXPECT_EQ(ram.read8(4), 0xEF);
    EXPECT_EQ(ram.read8(5), 0xBE);
    EXPECT_EQ(ram.read8(6), 0xAD);
    EXPECT_EQ(ram.read8(7), 0xDE);
    EXPECT_EQ(ram.read32(4), 0xDEADBEEFu);
}

TEST(RamTest, LoadBinaryCopiesBytesCorrectly) {
    rv32::Ram ram(64);

    const std::array<uint8_t, 4> program = {0x93, 0x00, 0xa0, 0x00};

    ram.load_binary(16, program);

    EXPECT_EQ(ram.read32(16), 0x00a00093u);
    EXPECT_EQ(ram.read8(15), 0x00);
    EXPECT_EQ(ram.read8(20), 0x00);
}

TEST(RamTest, OutOfBoundsThrowsException) {
    rv32::Ram ram(8);

    EXPECT_THROW((void)ram.read8(8), std::out_of_range);
    EXPECT_THROW((void)ram.read16(7), std::out_of_range);
    EXPECT_THROW((void)ram.read32(5), std::out_of_range);

    EXPECT_THROW(ram.write8(8, 0xFF), std::out_of_range);
    EXPECT_THROW(ram.write16(7, 0xFFFF), std::out_of_range);
    EXPECT_THROW(ram.write32(6, 0xFFFFFFFFu), std::out_of_range);

    EXPECT_THROW((void)ram.read32(0xFFFFFFFFu), std::out_of_range);

    const std::array<uint8_t, 4> data = {1, 2, 3, 4};
    EXPECT_THROW(ram.load_binary(6, data), std::out_of_range);
}