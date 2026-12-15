#ifndef DEVICE_HPP
#define DEVICE_HPP

#include <cstdint>

namespace rv32 {

class Device {
public:
    virtual ~Device() = default;

    [[nodiscard]] virtual uint8_t  read8(uint32_t offset) const = 0;
    [[nodiscard]] virtual uint16_t read16(uint32_t offset) const = 0;
    [[nodiscard]] virtual uint32_t read32(uint32_t offset) const = 0;

    virtual void write8(uint32_t offset, uint8_t value) = 0;
    virtual void write16(uint32_t offset, uint16_t value) = 0;
    virtual void write32(uint32_t offset, uint32_t value) = 0;
};

} 

#endif