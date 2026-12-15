#include "rv32/cpu.hpp"

namespace rv32
{

    namespace
    {
        [[nodiscard]] constexpr uint32_t arithmetic_shift_right(uint32_t val, uint32_t shamt) noexcept
        {
            if (shamt == 0)
            {
                return val;
            }
            const uint32_t logical = val >> shamt;
            const uint32_t sign_bit = val >> 31;
            const uint32_t sign_mask = (sign_bit != 0U) ? (~0U << (32U - shamt)) : 0U;
            return logical | sign_mask;
        }
    }

    Cpu::Cpu(Bus &bus, uint32_t entry_point) : bus_(bus)
    {
        reset(entry_point);
    }

    void Cpu::reset(uint32_t entry_point) noexcept
    {
        pc_ = entry_point;
        regs_.fill(0U);
        cycle_count_ = 0;
    }

    void Cpu::step()
    {
        const uint32_t raw_inst = bus_.load32(pc_);
        const DecodedInst inst = decode(raw_inst);
        execute(inst);

        regs_[0] = 0U;
        ++cycle_count_;
    }

    uint64_t Cpu::run(uint64_t max_cycles)
    {
        uint64_t executed = 0;
        try
        {
            while (executed < max_cycles)
            {
                step();
                ++executed;
            }
        }
        catch (const CpuHalted &)
        {
        }
        return executed;
    }

    void Cpu::execute(const DecodedInst &inst)
    {
        uint32_t next_pc = pc_ + 4U;

        switch (inst.opcode)
        {
        case opcode::LUI:
        {
            set_reg(inst.rd, static_cast<uint32_t>(inst.imm_u));
            break;
        }

        case opcode::AUIPC:
        {
            set_reg(inst.rd, pc_ + static_cast<uint32_t>(inst.imm_u));
            break;
        }

        case opcode::JAL:
        {
            set_reg(inst.rd, next_pc);
            next_pc = pc_ + static_cast<uint32_t>(inst.imm_j);
            break;
        }

        case opcode::JALR:
        {
            if (inst.funct3 != 0x0U)
            {
                throw IllegalInstruction("Invalid funct3 for JALR");
            }
            const uint32_t target = (get_reg(inst.rs1) + static_cast<uint32_t>(inst.imm_i)) & ~1U;
            set_reg(inst.rd, next_pc);
            next_pc = target;
            break;
        }

        case opcode::BRANCH:
        {
            const uint32_t src1 = get_reg(inst.rs1);
            const uint32_t src2 = get_reg(inst.rs2);
            bool take = false;

            switch (inst.funct3)
            {
            case 0x0U:
                take = (src1 == src2);
                break;
            case 0x1U:
                take = (src1 != src2);
                break;
            case 0x4U:
                take = (static_cast<int32_t>(src1) < static_cast<int32_t>(src2));
                break;
            case 0x5U:
                take = (static_cast<int32_t>(src1) >= static_cast<int32_t>(src2));
                break;
            case 0x6U:
                take = (src1 < src2);
                break;
            case 0x7U:
                take = (src1 >= src2);
                break;
            default:
                throw IllegalInstruction("Invalid funct3 for BRANCH");
            }

            if (take)
            {
                next_pc = pc_ + static_cast<uint32_t>(inst.imm_b);
            }
            break;
        }

        case opcode::LOAD:
        {
            const uint32_t addr = get_reg(inst.rs1) + static_cast<uint32_t>(inst.imm_i);
            uint32_t val = 0U;

            switch (inst.funct3)
            {
            case 0x0U:
                val = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(bus_.load8(addr))));
                break;
            case 0x1U:
                val = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(bus_.load16(addr))));
                break;
            case 0x2U:
                val = bus_.load32(addr);
                break;
            case 0x4U:
                val = static_cast<uint32_t>(bus_.load8(addr));
                break;
            case 0x5U:
                val = static_cast<uint32_t>(bus_.load16(addr));
                break;
            default:
                throw IllegalInstruction("Invalid funct3 for LOAD");
            }

            set_reg(inst.rd, val);
            break;
        }

        case opcode::STORE:
        {
            const uint32_t addr = get_reg(inst.rs1) + static_cast<uint32_t>(inst.imm_s);
            const uint32_t src2 = get_reg(inst.rs2);

            switch (inst.funct3)
            {
            case 0x0U:
                bus_.store8(addr, static_cast<uint8_t>(src2 & 0xFFU));
                break;
            case 0x1U:
                bus_.store16(addr, static_cast<uint16_t>(src2 & 0xFFFFU));
                break;
            case 0x2U:
                bus_.store32(addr, src2);
                break;
            default:
                throw IllegalInstruction("Invalid funct3 for STORE");
            }
            break;
        }

        case opcode::OP_IMM:
        {
            const uint32_t src1 = get_reg(inst.rs1);
            const uint32_t imm = static_cast<uint32_t>(inst.imm_i);
            const uint32_t shamt = inst.rs2;
            uint32_t res = 0U;

            switch (inst.funct3)
            {
            case 0x0U:
                res = src1 + imm;
                break;
            case 0x2U:
                res = (static_cast<int32_t>(src1) < static_cast<int32_t>(imm)) ? 1U : 0U;
                break;
            case 0x3U:
                res = (src1 < imm) ? 1U : 0U;
                break;
            case 0x4U:
                res = src1 ^ imm;
                break;
            case 0x6U:
                res = src1 | imm;
                break;
            case 0x7U:
                res = src1 & imm;
                break;
            case 0x1U:
                if (inst.funct7 != 0x00U)
                    throw IllegalInstruction("Invalid funct7 for SLLI");
                res = src1 << shamt;
                break;
            case 0x5U:
                if (inst.funct7 == 0x00U)
                {
                    res = src1 >> shamt;
                }
                else if (inst.funct7 == 0x20U)
                {
                    res = arithmetic_shift_right(src1, shamt);
                }
                else
                {
                    throw IllegalInstruction("Invalid funct7 for SRLI/SRAI");
                }
                break;
            default:
                throw IllegalInstruction("Invalid funct3 for OP_IMM");
            }

            set_reg(inst.rd, res);
            break;
        }

        case opcode::OP:
        {
            const uint32_t src1 = get_reg(inst.rs1);
            const uint32_t src2 = get_reg(inst.rs2);
            const uint32_t shamt = src2 & 0x1FU;
            uint32_t res = 0U;

            switch (inst.funct3)
            {
            case 0x0U:
                if (inst.funct7 == 0x00U)
                    res = src1 + src2;
                else if (inst.funct7 == 0x20U)
                    res = src1 - src2;
                else
                    throw IllegalInstruction("Invalid funct7 for ADD/SUB");
                break;
            case 0x1U:
                if (inst.funct7 != 0x00U)
                    throw IllegalInstruction("Invalid funct7 for SLL");
                res = src1 << shamt;
                break;
            case 0x2U:
                if (inst.funct7 != 0x00U)
                    throw IllegalInstruction("Invalid funct7 for SLT");
                res = (static_cast<int32_t>(src1) < static_cast<int32_t>(src2)) ? 1U : 0U;
                break;
            case 0x3U:
                if (inst.funct7 != 0x00U)
                    throw IllegalInstruction("Invalid funct7 for SLTU");
                res = (src1 < src2) ? 1U : 0U;
                break;
            case 0x4U:
                if (inst.funct7 != 0x00U)
                    throw IllegalInstruction("Invalid funct7 for XOR");
                res = src1 ^ src2;
                break;
            case 0x5U:
                if (inst.funct7 == 0x00U)
                    res = src1 >> shamt;
                else if (inst.funct7 == 0x20U)
                    res = arithmetic_shift_right(src1, shamt);
                else
                    throw IllegalInstruction("Invalid funct7 for SRL/SRA");
                break;
            case 0x6U:
                if (inst.funct7 != 0x00U)
                    throw IllegalInstruction("Invalid funct7 for OR");
                res = src1 | src2;
                break;
            case 0x7U:
                if (inst.funct7 != 0x00U)
                    throw IllegalInstruction("Invalid funct7 for AND");
                res = src1 & src2;
                break;
            default:
                throw IllegalInstruction("Invalid funct3 for OP");
            }

            set_reg(inst.rd, res);
            break;
        }

        case opcode::MISC_MEM:
        {
            if (inst.funct3 != 0x0U)
            {
                throw IllegalInstruction("Invalid funct3 for MISC_MEM");
            }
            break;
        }

        case opcode::SYSTEM:
        {
            if (inst.funct3 == 0x0U)
            {
                if (inst.imm_i == 0)
                {
                    throw CpuHalted("ECALL executed");
                }
                if (inst.imm_i == 1)
                {
                    throw CpuHalted("EBREAK executed");
                }
            }
            throw IllegalInstruction("Unsupported SYSTEM instruction");
        }

        default:
            throw IllegalInstruction("Unknown opcode");
        }

        pc_ = next_pc;
    }

}