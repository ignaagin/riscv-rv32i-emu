#include "rv32/bus.hpp"
#include "rv32/cpu.hpp"
#include "rv32/ram.hpp"
#include <array>
#include <gtest/gtest.h>

namespace
{
    class CpuFixture : public ::testing::Test
    {
    protected:
        static constexpr uint32_t kBaseAddr = 0x8000'0000U;
        rv32::Ram ram{4096};
        rv32::Bus bus{};
        rv32::Cpu cpu{bus, kBaseAddr};

        void SetUp() override
        {
            bus.attach_device(kBaseAddr, 4096, &ram);
            cpu.reset(kBaseAddr);
        }

        void load_program(std::span<const uint32_t> words)
        {
            for (size_t i = 0; i < words.size(); ++i)
            {
                ram.write32(static_cast<uint32_t>(i * 4), words[i]);
            }
        }
    };
}

TEST_F(CpuFixture, X0RemainsHardwiredToZero)
{
    cpu.set_reg(1, 100);
    cpu.set_reg(2, 200);

    const std::array<uint32_t, 2> prog = {
        0x02a00013U,
        0x00208033U};
    load_program(prog);

    cpu.step();
    EXPECT_EQ(cpu.get_reg(0), 0U);

    cpu.step();
    EXPECT_EQ(cpu.get_reg(0), 0U);
}

TEST_F(CpuFixture, SignExtensionOnByteAndHalfwordLoads)
{
    ram.write32(0x100U, 0x0000'80FFU);

    const std::array<uint32_t, 5> prog = {
        0x800000b7U,
        0x10008103U,
        0x1000c183U,
        0x10009203U,
        0x1000d283U};
    load_program(prog);

    for (int i = 0; i < 5; ++i)
    {
        cpu.step();
    }

    EXPECT_EQ(cpu.get_reg(2), 0xFFFF'FFFFU);
    EXPECT_EQ(cpu.get_reg(3), 0x0000'00FFU);
    EXPECT_EQ(cpu.get_reg(4), 0xFFFF'80FFU);
    EXPECT_EQ(cpu.get_reg(5), 0x0000'80FFU);
}

TEST_F(CpuFixture, ExecutesFibonacciLoopAndStoresResultInRam)
{
    const std::array<uint32_t, 11> fibonacci_prog = {
        0x00000093U,
        0x00100113U,
        0x00a00193U,
        0x00208233U,
        0x00010093U,
        0x00020113U,
        0xfff18193U,
        0xfe0198e3U,
        0x800002b7U,
        0x2012a023U,
        0x00100073U};
    load_program(fibonacci_prog);

    const uint64_t executed = cpu.run(1000);

    EXPECT_EQ(executed, 55U);
    EXPECT_EQ(cpu.get_reg(1), 55U);
    EXPECT_EQ(ram.read32(0x200U), 55U);
}