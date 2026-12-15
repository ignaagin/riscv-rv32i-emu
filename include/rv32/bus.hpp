#ifndef BUS_HPP
#define BUS_HPP

#include "device.hpp"
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace rv32 {

class BusFault final : public std::runtime_error {
public:
    explicit BusFault(const std::string& msg) : std::runtime_error(msg) {}
};

struct MemoryRegion {
    uint32_t base_addr;
    uint32_t size;
    Device* device;
};

class Bus {
public:
    void attach_device(uint32_t base_addr, uint32_t size, Device* device);

    [[nodiscard]] uint8_t  load8(uint32_t addr) const;
    [[nodiscard]] uint16_t load16(uint32_t addr) const;
    [[nodiscard]] uint32_t load32(uint32_t addr) const;

    void store8(uint32_t addr, uint8_t value);
    void store16(uint32_t addr, uint16_t value);
    void store32(uint32_t addr, uint32_t value);

private:
    [[nodiscard]] const MemoryRegion& resolve(uint32_t addr, uint32_t access_size) const;

    std::vector<MemoryRegion> regions_;
};

} 

#endif