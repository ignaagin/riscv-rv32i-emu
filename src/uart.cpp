#include "rv32/uart.hpp"

namespace rv32 {

uint8_t Uart::read8(uint32_t offset) const {
    if (offset == kRegLsr) {
        return kLsrTxEmpty;
    }
    return 0U;
}

uint16_t Uart::read16(uint32_t offset) const {
    return static_cast<uint16_t>(read8(offset));
}

uint32_t Uart::read32(uint32_t offset) const {
    return static_cast<uint32_t>(read8(offset));
}

void Uart::write8(uint32_t offset, uint8_t value) {
    if (offset == kRegTxRx) {
        const char ch = static_cast<char>(value);
        out_ << ch << std::flush;
        tx_buffer_.push_back(ch);
    }
}

void Uart::write16(uint32_t offset, uint16_t value) {
    write8(offset, static_cast<uint8_t>(value & 0xFFU));
}

void Uart::write32(uint32_t offset, uint32_t value) {
    write8(offset, static_cast<uint8_t>(value & 0xFFU));
}

} 