#include "rv32/bus.hpp"
#include "rv32/ram.hpp"
#include <gtest/gtest.h>

TEST(BusTest, RoutesReadsAndWritesWithOffsetTranslation) {
    rv32::Bus bus;
    rv32::Ram ram(1024);

    bus.attach_device(0x80000000u, 1024, &ram);

    bus.store32(0x80000000u, 0xCAFEBABEu);
    bus.store16(0x80000010u, 0x1234u);
    bus.store8(0x80000020u, 0x7Fu);

    EXPECT_EQ(bus.load32(0x80000000u), 0xCAFEBABEu);
    EXPECT_EQ(bus.load16(0x80000010u), 0x1234u);
    EXPECT_EQ(bus.load8(0x80000020u), 0x7Fu);

    EXPECT_EQ(ram.read32(0x0), 0xCAFEBABEu);
}

TEST(BusTest, RoutesMultipleDevicesIndependently) {
    rv32::Bus bus;
    rv32::Ram mmio_mock(64);
    rv32::Ram main_ram(256);

    bus.attach_device(0x10000000u, 64, &mmio_mock);
    bus.attach_device(0x80000000u, 256, &main_ram);

    bus.store8(0x10000000u, 'A');
    bus.store32(0x80000000u, 0x11223344u);

    EXPECT_EQ(mmio_mock.read8(0), 'A');
    EXPECT_EQ(main_ram.read32(0), 0x11223344u);
}

TEST(BusTest, RejectsInvalidOrOverlappingRegions) {
    rv32::Bus bus;
    rv32::Ram r1(256);
    rv32::Ram r2(256);

    EXPECT_THROW(bus.attach_device(0x1000u, 256, nullptr), std::invalid_argument);
    EXPECT_THROW(bus.attach_device(0x1000u, 0, &r1), std::invalid_argument);
    EXPECT_THROW(bus.attach_device(0xFFFF'FF00u, 512, &r1), std::invalid_argument);

    bus.attach_device(0x1000u, 256, &r1); 

    EXPECT_THROW(bus.attach_device(0x1080u, 256, &r2), std::invalid_argument);
    EXPECT_THROW(bus.attach_device(0x0F80u, 256, &r2), std::invalid_argument);
    EXPECT_THROW(bus.attach_device(0x1000u, 256, &r2), std::invalid_argument);

    EXPECT_NO_THROW(bus.attach_device(0x1100u, 256, &r2));
}

TEST(BusTest, ThrowsBusFaultOnUnmappedOrBoundaryCrossingAccess) {
    rv32::Bus bus;
    rv32::Ram ram(16);
    bus.attach_device(0x80000000u, 16, &ram); 

    EXPECT_THROW((void)bus.load32(0x00000000u), rv32::BusFault);
    EXPECT_THROW(bus.store8(0x7FFFFFFFu, 1), rv32::BusFault);

    EXPECT_THROW((void)bus.load32(0x8000000Eu), rv32::BusFault);
    EXPECT_THROW(bus.store16(0x8000000Fu, 0xFFFFu), rv32::BusFault);
}