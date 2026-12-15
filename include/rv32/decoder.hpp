#ifndef DECODER_HPP
#define DECODER_HPP

#include <cstdint>

namespace rv32
{

    namespace opcode
    {
        inline constexpr uint8_t LOAD = 0x03;
        inline constexpr uint8_t MISC_MEM = 0x0F;
        inline constexpr uint8_t OP_IMM = 0x13;
        inline constexpr uint8_t AUIPC = 0x17;
        inline constexpr uint8_t STORE = 0x23;
        inline constexpr uint8_t OP = 0x33;
        inline constexpr uint8_t LUI = 0x37;
        inline constexpr uint8_t BRANCH = 0x63;
        inline constexpr uint8_t JALR = 0x67;
        inline constexpr uint8_t JAL = 0x6F;
        inline constexpr uint8_t SYSTEM = 0x73;
    }

    struct DecodedInst
    {
        uint8_t opcode{0};
        uint8_t rd{0};
        uint8_t funct3{0};
        uint8_t rs1{0};
        uint8_t rs2{0};
        uint8_t funct7{0};

        int32_t imm_i{0};
        int32_t imm_s{0};
        int32_t imm_b{0};
        int32_t imm_u{0};
        int32_t imm_j{0};
    };

    template <unsigned Bits>
    [[nodiscard]] constexpr int32_t sign_extend(uint32_t value) noexcept
    {
        static_assert(Bits > 0 && Bits < 32, "Bits must be between 1 and 31");
        constexpr uint32_t mask = 1U << (Bits - 1);
        return static_cast<int32_t>((value ^ mask) - mask);
    }

    [[nodiscard]] constexpr DecodedInst decode(uint32_t raw) noexcept
    {
        DecodedInst inst{};

        inst.opcode = static_cast<uint8_t>(raw & 0x7FU);
        inst.rd = static_cast<uint8_t>((raw >> 7) & 0x1FU);
        inst.funct3 = static_cast<uint8_t>((raw >> 12) & 0x07U);
        inst.rs1 = static_cast<uint8_t>((raw >> 15) & 0x1FU);
        inst.rs2 = static_cast<uint8_t>((raw >> 20) & 0x1FU);
        inst.funct7 = static_cast<uint8_t>((raw >> 25) & 0x7FU);

        const uint32_t raw_i = (raw >> 20) & 0xFFFU;
        inst.imm_i = sign_extend<12>(raw_i);

        const uint32_t raw_s = (((raw >> 25) & 0x7FU) << 5) |
                               ((raw >> 7) & 0x1FU);
        inst.imm_s = sign_extend<12>(raw_s);

        const uint32_t raw_b = (((raw >> 31) & 0x01U) << 12) |
                               (((raw >> 7) & 0x01U) << 11) |
                               (((raw >> 25) & 0x3FU) << 5) |
                               (((raw >> 8) & 0x0FU) << 1);
        inst.imm_b = sign_extend<13>(raw_b);

        inst.imm_u = static_cast<int32_t>(raw & 0xFFFF'F000U);

        const uint32_t raw_j = (((raw >> 31) & 0x01U) << 20) |
                               (((raw >> 12) & 0xFFU) << 12) |
                               (((raw >> 20) & 0x01U) << 11) |
                               (((raw >> 21) & 0x3FFU) << 1);
        inst.imm_j = sign_extend<21>(raw_j);

        return inst;
    }

}

#endif