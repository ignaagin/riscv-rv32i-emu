#include "rv32/bus.hpp"

namespace rv32 {

void Bus::attach_device(uint32_t base_addr, uint32_t size, Device* device) {
    if (device == nullptr) {
        throw std::invalid_argument("Cannot attach null device to bus");
    }
    if (size == 0) {
        throw std::invalid_argument("Cannot attach device with zero size");
    }

    const uint64_t new_start = base_addr;
    const uint64_t new_end   = new_start + size;

    if (new_end > 0x1'0000'0000ULL) {
        throw std::invalid_argument("Device memory region exceeds 32-bit address space");
    }

    for (const auto& region : regions_) {
        const uint64_t reg_start = region.base_addr;
        const uint64_t reg_end   = reg_start + region.size;

        if (new_start < reg_end && reg_start < new_end) {
            throw std::invalid_argument("Overlapping memory region on bus");
        }
    }

    regions_.push_back({base_addr, size, device});
}

const MemoryRegion& Bus::resolve(uint32_t addr, uint32_t access_size) const {
    const uint64_t req_start = addr;
    const uint64_t req_end   = req_start + access_size;

    for (const auto& region : regions_) {
        const uint64_t reg_start = region.base_addr;
        const uint64_t reg_end   = reg_start + region.size;

        if (req_start >= reg_start && req_end <= reg_end) {
            return region;
        }
    }

    throw BusFault("Bus fault: unmapped or partial out-of-bounds memory access");
}

uint8_t Bus::load8(uint32_t addr) const {
    const auto& region = resolve(addr, 1);
    return region.device->read8(addr - region.base_addr);
}

uint16_t Bus::load16(uint32_t addr) const {
    const auto& region = resolve(addr, 2);
    return region.device->read16(addr - region.base_addr);
}

uint32_t Bus::load32(uint32_t addr) const {
    const auto& region = resolve(addr, 4);
    return region.device->read32(addr - region.base_addr);
}

void Bus::store8(uint32_t addr, uint8_t value) {
    const auto& region = resolve(addr, 1);
    region.device->write8(addr - region.base_addr, value);
}

void Bus::store16(uint32_t addr, uint16_t value) {
    const auto& region = resolve(addr, 2);
    region.device->write16(addr - region.base_addr, value);
}

void Bus::store32(uint32_t addr, uint32_t value) {
    const auto& region = resolve(addr, 4);
    region.device->write32(addr - region.base_addr, value);
}

} 