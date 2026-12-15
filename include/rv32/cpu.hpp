#ifndef CPU_HPP
#define CPU_HPP

#include "bus.hpp"
#include "decoder.hpp"
#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace rv32
{

    class IllegalInstruction final : public std::runtime_error
    {
    public:
        explicit IllegalInstruction(const std::string &msg) : std::runtime_error(msg) {}
    };

    class CpuHalted final : public std::runtime_error
    {
    public:
        explicit CpuHalted(const std::string &msg) : std::runtime_error(msg) {}
    };

    class Cpu
    {
    public:
        static constexpr uint32_t kDefaultResetVector = 0x8000'0000U;

        explicit Cpu(Bus &bus, uint32_t entry_point = kDefaultResetVector);

        void step();

        uint64_t run(uint64_t max_cycles = 100'000);

        void reset(uint32_t entry_point = kDefaultResetVector) noexcept;

        [[nodiscard]] uint32_t get_reg(uint8_t idx) const noexcept
        {
            return idx == 0 ? 0U : regs_[idx & 0x1FU];
        }

        void set_reg(uint8_t idx, uint32_t value) noexcept
        {
            const uint8_t reg_idx = idx & 0x1FU;
            if (reg_idx != 0)
            {
                regs_[reg_idx] = value;
            }
        }

        [[nodiscard]] uint32_t pc() const noexcept { return pc_; }
        void set_pc(uint32_t new_pc) noexcept { pc_ = new_pc; }
        [[nodiscard]] uint64_t cycles() const noexcept { return cycle_count_; }

    private:
        void execute(const DecodedInst &inst);

        Bus &bus_;
        uint32_t pc_{kDefaultResetVector};
        std::array<uint32_t, 32> regs_{};
        uint64_t cycle_count_{0};
    };

}

#endif