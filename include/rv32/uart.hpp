#ifndef UART_HPP
#define UART_HPP

#include "device.hpp"
#include <cstdint>
#include <ostream>
#include <iostream>
#include <string>

namespace rv32
{

    class Uart final : public Device
    {
    public:
        static constexpr uint32_t kRegTxRx = 0x00U;
        static constexpr uint32_t kRegLsr = 0x05U;
        static constexpr uint8_t kLsrTxEmpty = 0x60U;

        explicit Uart(std::ostream &out = std::cout) noexcept : out_(out) {}

        [[nodiscard]] uint8_t read8(uint32_t offset) const override;
        [[nodiscard]] uint16_t read16(uint32_t offset) const override;
        [[nodiscard]] uint32_t read32(uint32_t offset) const override;

        void write8(uint32_t offset, uint8_t value) override;
        void write16(uint32_t offset, uint16_t value) override;
        void write32(uint32_t offset, uint32_t value) override;

        [[nodiscard]] const std::string &tx_history() const noexcept { return tx_buffer_; }
        void clear_history() noexcept { tx_buffer_.clear(); }

    private:
        std::ostream &out_;
        std::string tx_buffer_;
    };

}

#endif