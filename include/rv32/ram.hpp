#ifndef RAM_HPP
#define RAM_HPP

#include "device.hpp"
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace rv32
{
    class Ram final : public Device
    {
    private:
        void check_bounds(uint32_t offset, std::size_t access_size) const;
        std::vector<uint8_t> mem_;

    public:
        explicit Ram(std::size_t size_bytes);
        [[nodiscard]] uint8_t read8(uint32_t offset) const override;
        [[nodiscard]] uint16_t read16(uint32_t offset) const override;
        [[nodiscard]] uint32_t read32(uint32_t offset) const override;

        void write8(uint32_t offset, uint8_t value) override;
        void write16(uint32_t offset, uint16_t value) override;
        void write32(uint32_t offset, uint32_t value) override;

        void load_binary(uint32_t offset, std::span<const uint8_t> data);

        [[nodiscard]] std::size_t size() const noexcept { return mem_.size(); }
    };
};

#endif