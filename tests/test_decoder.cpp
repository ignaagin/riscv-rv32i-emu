#include "rv32/decoder.hpp"
#include <gtest/gtest.h>

static_assert(rv32::decode(0x00a00093u).imm_i == 10);
static_assert(rv32::decode(0xffc10113u).imm_i == -4);

TEST(DecoderTest, DecodesRTypeInstruction) {
    constexpr uint32_t raw = 0x402081b3u;
    const auto inst = rv32::decode(raw);

    EXPECT_EQ(inst.opcode, rv32::opcode::OP);
    EXPECT_EQ(inst.rd, 3u);
    EXPECT_EQ(inst.funct3, 0x0u);
    EXPECT_EQ(inst.rs1, 1u);
    EXPECT_EQ(inst.rs2, 2u);
    EXPECT_EQ(inst.funct7, 0x20u);
}

TEST(DecoderTest, DecodesITypePositiveAndNegative) {
    const auto pos = rv32::decode(0x00a00093u);
    EXPECT_EQ(pos.opcode, rv32::opcode::OP_IMM);
    EXPECT_EQ(pos.rd, 1u);
    EXPECT_EQ(pos.rs1, 0u);
    EXPECT_EQ(pos.funct3, 0x0u);
    EXPECT_EQ(pos.imm_i, 10);

    const auto neg = rv32::decode(0xff010113u);
    EXPECT_EQ(neg.opcode, rv32::opcode::OP_IMM);
    EXPECT_EQ(neg.rd, 2u);
    EXPECT_EQ(neg.rs1, 2u);
    EXPECT_EQ(neg.imm_i, -16);
}

TEST(DecoderTest, DecodesSTypePositiveAndNegative) {
    const auto pos = rv32::decode(0x00112423u);
    EXPECT_EQ(pos.opcode, rv32::opcode::STORE);
    EXPECT_EQ(pos.funct3, 0x2u);
    EXPECT_EQ(pos.rs1, 2u);
    EXPECT_EQ(pos.rs2, 1u);
    EXPECT_EQ(pos.imm_s, 8);

    const auto neg = rv32::decode(0xfe112e23u);
    EXPECT_EQ(neg.opcode, rv32::opcode::STORE);
    EXPECT_EQ(neg.rs1, 2u);
    EXPECT_EQ(neg.rs2, 1u);
    EXPECT_EQ(neg.imm_s, -4);
}

TEST(DecoderTest, DecodesBTypeForwardAndBackwardBranches) {
    const auto fwd = rv32::decode(0x00208463u);
    EXPECT_EQ(fwd.opcode, rv32::opcode::BRANCH);
    EXPECT_EQ(fwd.funct3, 0x0u);
    EXPECT_EQ(fwd.rs1, 1u);
    EXPECT_EQ(fwd.rs2, 2u);
    EXPECT_EQ(fwd.imm_b, 8);

    const auto bwd = rv32::decode(0xfe009ee3u);
    EXPECT_EQ(bwd.opcode, rv32::opcode::BRANCH);
    EXPECT_EQ(bwd.funct3, 0x1u);
    EXPECT_EQ(bwd.rs1, 1u);
    EXPECT_EQ(bwd.rs2, 0u);
    EXPECT_EQ(bwd.imm_b, -4);
}

TEST(DecoderTest, DecodesUTypeInstruction) {
    const auto inst = rv32::decode(0x123452b7u);
    EXPECT_EQ(inst.opcode, rv32::opcode::LUI);
    EXPECT_EQ(inst.rd, 5u);
    EXPECT_EQ(inst.imm_u, 0x12345000);
}

TEST(DecoderTest, DecodesJTypeForwardAndBackwardJumps) {
    const auto fwd = rv32::decode(0x010000efu);
    EXPECT_EQ(fwd.opcode, rv32::opcode::JAL);
    EXPECT_EQ(fwd.rd, 1u);
    EXPECT_EQ(fwd.imm_j, 16);

    const auto bwd = rv32::decode(0xff9ff06fu);
    EXPECT_EQ(bwd.opcode, rv32::opcode::JAL);
    EXPECT_EQ(bwd.rd, 0u);
    EXPECT_EQ(bwd.imm_j, -8);
}