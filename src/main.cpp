#include "rv32/bus.hpp"
#include "rv32/cpu.hpp"
#include "rv32/ram.hpp"
#include "rv32/uart.hpp"
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <vector>

namespace {

constexpr uint32_t kUartBase = 0x1000'0000U;
constexpr uint32_t kRamBase  = 0x8000'0000U;
constexpr std::size_t kRamSize = 1024 * 1024; 

std::vector<uint8_t> load_file(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        throw std::runtime_error("Unable to open binary file: " + path);
    }
    const auto size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> buffer(static_cast<std::size_t>(size));
    if (!file.read(reinterpret_cast<char*>(buffer.data()), size)) {
        throw std::runtime_error("Failed reading binary file: " + path);
    }
    return buffer;
}

void load_embedded_demo(rv32::Ram& ram) {
    const std::array<uint32_t, 9> code = {
        0x100000b7U, 
        0x80000137U, 
        0x04010113U, 
        0x00014183U, 
        0x00018863U, 
        0x00308023U, 
        0x00110113U, 
        0xff1ff06fU, 
        0x00100073U  
    };

    for (std::size_t i = 0; i < code.size(); ++i) {
        ram.write32(static_cast<uint32_t>(i * 4), code[i]);
    }

    const char msg[] = "Hi everyone!\n";
    ram.load_binary(0x40U, std::span<const uint8_t>(
        reinterpret_cast<const uint8_t*>(msg), sizeof(msg)
    ));
}

} 

int main(int argc, char* argv[]) {
    try {
        rv32::Bus bus;
        rv32::Ram ram(kRamSize);
        rv32::Uart uart(std::cout);

        bus.attach_device(kUartBase, 0x100U, &uart);
        bus.attach_device(kRamBase, static_cast<uint32_t>(kRamSize), &ram);

        if (argc > 1) {
            const auto binary = load_file(argv[1]);
            ram.load_binary(0x0U, binary);
        } else {
            load_embedded_demo(ram);
        }

        rv32::Cpu cpu(bus, kRamBase);
        const uint64_t cycles = cpu.run(1'000'000);

        std::cout << "\n[CPU Halted] Executed cycles: " << cycles
                  << " | Final PC: 0x" << std::hex << cpu.pc() << std::dec << "\n";
        return 0;

    } catch (const std::exception& ex) {
        std::cerr << "\n[Hardware Fault] " << ex.what() << "\n";
        return 1;
    }
}