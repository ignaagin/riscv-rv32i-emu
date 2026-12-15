# RISC-V RV32I Architectural Simulator

Cycle-stepped RISC-V (`RV32I`) emulator and interactive visual debugger written in modern **C++20**.

## Features
- **Full RV32I Base Integer ISA:** Complete implementation of all 37 unprivileged base instructions (`LUI`, `AUIPC`, `JAL`, `JALR`, `BRANCH`, `LOAD`, `STORE`, `OP-IMM`, `OP`, `FENCE`, `ECALL`/`EBREAK`).
- **Decoupled Bus & MMIO Architecture:** Clean separation between CPU execution core, address bus routing, and memory-mapped devices (`RAM` and `NS16550A`-compatible `UART`).
- **Interactive Visual Debugger (`rv32_gui`):** Real-time register inspection (ABI names, hex/decimal, change highlighting), instruction memory viewer, UART serial console, and step/run execution controls built with **Dear ImGui + GLFW + OpenGL**.
  <img width="1920" height="1047" alt="Screenshot" src="https://github.com/user-attachments/assets/67156c73-d6da-445c-b9e8-c4d03ae35d84" />

- **Strict Quality & Testing:** Compiled with `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion`, AddressSanitizer/UBSan support, and unit test coverage via **GoogleTest**.

## Architecture
```text
├── include/rv32/    # Core headers (Cpu, Decoder, Bus, Device, Ram, Uart)
├── src/
│   ├── *.cpp        # Core hardware emulation library (rv32_core)
│   ├── main.cpp     # Headless CLI runner (rv32_cli)
│   └── gui_main.cpp # ImGui + OpenGL visual debugger (rv32_gui)
└── tests/           # GoogleTest unit & integration suite
```

## Memory Map
| Base Address | Size | Device | Description |
| :--- | :--- | :--- | :--- |
| `0x10000000` | `256 B` | `UART` | Memory-mapped serial console (`THR` @ `0x00`, `LSR` @ `0x05`) |
| `0x80000000` | `1 MB` | `RAM` | Main Little-Endian instruction and data memory |

## Build & Run

### Prerequisites
- C++20 compiler (`g++ >= 10` or `clang++ >= 12`) & `CMake >= 3.20`
- OpenGL & X11 dev libraries (for GUI): `libgl1-mesa-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev`

### Compile
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```
*(Pass `-DENABLE_GUI=OFF` to build headless CLI and tests only).*

### Execute
```bash
# Run unit tests
ctest --test-dir build --output-on-failure

# Launch visual debugger
./build/rv32_gui

# Run headless CLI with a flat binary
./build/rv32_cli firmware.bin
```
