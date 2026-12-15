#include "rv32/ram.hpp"
#include <algorithm>
#include <stdexcept>

namespace rv32 {

Ram::Ram(std::size_t size_bytes) : mem_(size_bytes, 0) {}

void Ram::check_bounds(uint32_t offset, std::size_t access_size) const {
    const auto end = static_cast<std::size_t>(offset) + access_size;
    if (end > mem_.size()) {
        throw std::out_of_range("RAM access out of bounds");
    }
}

uint8_t Ram::read8(uint32_t offset) const {
    check_bounds(offset, 1);
    return mem_[offset];
}

uint16_t Ram::read16(uint32_t offset) const {
    check_bounds(offset, 2);
    return static_cast<uint16_t>(
        static_cast<uint16_t>(mem_[offset]) |
        (static_cast<uint16_t>(mem_[offset + 1]) << 8)
    );
}

uint32_t Ram::read32(uint32_t offset) const {
    check_bounds(offset, 4);
    return static_cast<uint32_t>(mem_[offset]) |
           (static_cast<uint32_t>(mem_[offset + 1]) << 8) |
           (static_cast<uint32_t>(mem_[offset + 2]) << 16) |
           (static_cast<uint32_t>(mem_[offset + 3]) << 24);
}

void Ram::write8(uint32_t offset, uint8_t value) {
    check_bounds(offset, 1);
    mem_[offset] = value;
}

void Ram::write16(uint32_t offset, uint16_t value) {
    check_bounds(offset, 2);
    mem_[offset]     = static_cast<uint8_t>(value & 0xFF);
    mem_[offset + 1] = static_cast<uint8_t>((value >> 8) & 0xFF);
}

void Ram::write32(uint32_t offset, uint32_t value) {
    check_bounds(offset, 4);
    mem_[offset]     = static_cast<uint8_t>(value & 0xFF);
    mem_[offset + 1] = static_cast<uint8_t>((value >> 8) & 0xFF);
    mem_[offset + 2] = static_cast<uint8_t>((value >> 16) & 0xFF);
    mem_[offset + 3] = static_cast<uint8_t>((value >> 24) & 0xFF);
}

void Ram::load_binary(uint32_t offset, std::span<const uint8_t> data) {
    check_bounds(offset, data.size());
    std::copy(data.begin(), data.end(), mem_.begin() + static_cast<std::ptrdiff_t>(offset));
}

} 