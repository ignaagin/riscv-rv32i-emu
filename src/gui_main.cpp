#include "rv32/bus.hpp"
#include "rv32/cpu.hpp"
#include "rv32/ram.hpp"
#include "rv32/uart.hpp"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr uint32_t kUartBase   = 0x1000'0000U;
constexpr uint32_t kRamBase    = 0x8000'0000U;
constexpr std::size_t kRamSize = 1024 * 1024; 

constexpr std::array<const char*, 32> kAbiNames = {
    "zero", "ra", "sp",  "gp",  "tp", "t0", "t1", "t2",
    "s0",   "s1", "a0",  "a1",  "a2", "a3", "a4", "a5",
    "a6",   "a7", "s2",  "s3",  "s4", "s5", "s6", "s7",
    "s8",   "s9", "s10", "s11", "t3", "t4", "t5", "t6"
};

enum class DemoProgram {
    UartHello = 0,
    Fibonacci = 1,
    ExternalBin = 2
};

struct EmulatorState {
    std::ostringstream null_stream;
    rv32::Bus bus{};
    rv32::Ram ram{kRamSize};
    rv32::Uart uart{null_stream};
    rv32::Cpu cpu{bus, kRamBase};

    std::array<uint32_t, 32> prev_regs{};
    int last_changed_reg{-1};

    bool running{false};
    bool halted{false};
    std::string status_msg{"Ready"};
    int steps_per_frame{1};

    DemoProgram active_demo{DemoProgram::UartHello};
    char bin_path[256]{"firmware.bin"};

    EmulatorState() {
        bus.attach_device(kUartBase, 0x100U, &uart);
        bus.attach_device(kRamBase, static_cast<uint32_t>(kRamSize), &ram);
        load_selected_program();
    }

    void snapshot_regs() {
        for (uint8_t i = 0; i < 32; ++i) {
            prev_regs[i] = cpu.get_reg(i);
        }
    }

    void detect_changed_reg() {
        last_changed_reg = -1;
        for (uint8_t i = 1; i < 32; ++i) {
            if (cpu.get_reg(i) != prev_regs[i]) {
                last_changed_reg = static_cast<int>(i);
                break;
            }
        }
    }

    void load_uart_demo() {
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

    void load_fibonacci_demo() {
        const std::array<uint32_t, 11> code = {
            0x00000093U, 
            0x00100113U, 
            0x00a00193U, 
            0x00208233U, 
            0x00010093U, 
            0x00020113U, 
            0xfff18193U, 
            0xfe0198e3U, 
            0x800002b7U, 
            0x2012a023U, 
            0x00100073U  
        };
        for (std::size_t i = 0; i < code.size(); ++i) {
            ram.write32(static_cast<uint32_t>(i * 4), code[i]);
        }
    }

    void load_external_bin() {
        std::ifstream file(bin_path, std::ios::binary | std::ios::ate);
        if (!file) {
            throw std::runtime_error(std::string("Unable to open: ") + bin_path);
        }
        const auto size = file.tellg();
        file.seekg(0, std::ios::beg);
        std::vector<uint8_t> buf(static_cast<std::size_t>(size));
        if (!file.read(reinterpret_cast<char*>(buf.data()), size)) {
            throw std::runtime_error("Error while reading binary file\n");
        }
        ram.load_binary(0x0U, buf);
    }

    void load_selected_program() {
        running = false;
        halted = false;
        last_changed_reg = -1;
        uart.clear_history();
        ram = rv32::Ram(kRamSize);
        cpu.reset(kRamBase);
        prev_regs.fill(0U);

        try {
            if (active_demo == DemoProgram::UartHello) {
                load_uart_demo();
                status_msg = "Loading: Demo UART Hello World";
            } else if (active_demo == DemoProgram::Fibonacci) {
                load_fibonacci_demo();
                status_msg = "Loading: Demo Fibonacci(10) -> result in x1 and RAM[0x200]";
            } else {
                load_external_bin();
                status_msg = std::string("Loading binary: ") + bin_path;
            }
        } catch (const std::exception& ex) {
            halted = true;
            status_msg = std::string("Error: ") + ex.what();
        }
    }

    void step_once() {
        if (halted) return;
        snapshot_regs();
        try {
            cpu.step();
            detect_changed_reg();
        } catch (const rv32::CpuHalted& h) {
            running = false;
            halted = true;
            status_msg = std::string("Stopped: ") + h.what();
        } catch (const std::exception& ex) {
            running = false;
            halted = true;
            status_msg = std::string("Fault: ") + ex.what();
        }
    }
};

void render_ui(EmulatorState& emu) {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);

    constexpr ImGuiWindowFlags host_flags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize   | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoBringToFrontOnFocus;

    ImGui::Begin("RV32I Debugger", nullptr, host_flags);

    ImGui::Text("Program:");
    ImGui::SameLine();
    int demo_idx = static_cast<int>(emu.active_demo);
    ImGui::SetNextItemWidth(180.0f);
    if (ImGui::Combo("##demo", &demo_idx, "Demo UART Hello\0Demo Fibonacci(10)\0File .bin\0")) {
        emu.active_demo = static_cast<DemoProgram>(demo_idx);
        emu.load_selected_program();
    }

    if (emu.active_demo == DemoProgram::ExternalBin) {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(220.0f);
        ImGui::InputText("##binpath", emu.bin_path, sizeof(emu.bin_path));
        ImGui::SameLine();
        if (ImGui::Button("Load")) {
            emu.load_selected_program();
        }
    }

    ImGui::Separator();

    ImGui::BeginDisabled(emu.halted);
    if (ImGui::Button("Step (1 cycle)")) {
        emu.running = false;
        emu.step_once();
    }
    ImGui::SameLine();
    if (ImGui::Button(emu.running ? "Pause" : "Run")) {
        emu.running = !emu.running;
    }
    ImGui::EndDisabled();

    ImGui::SameLine();
    if (ImGui::Button("Reset")) {
        emu.load_selected_program();
    }

    ImGui::SameLine();
    ImGui::SetNextItemWidth(150.0f);
    ImGui::SliderInt("Cycles/frame", &emu.steps_per_frame, 1, 500);

    ImGui::SameLine();
    ImGui::Text("| PC: 0x%08X | Cycles: %llu | State: %s",
                emu.cpu.pc(),
                static_cast<unsigned long long>(emu.cpu.cycles()),
                emu.status_msg.c_str());

    ImGui::Separator();

    ImGui::BeginChild("RegsPane", ImVec2(370.0f, 0.0f), ImGuiChildFlags_Borders);
    ImGui::TextUnformatted("Int regs (x0 - x31)");
    ImGui::Separator();

    if (ImGui::BeginTable("regs_table", 4, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Reg", ImGuiTableColumnFlags_WidthFixed, 40.0f);
        ImGui::TableSetupColumn("ABI", ImGuiTableColumnFlags_WidthFixed, 45.0f);
        ImGui::TableSetupColumn("Hex", ImGuiTableColumnFlags_WidthFixed, 95.0f);
        ImGui::TableSetupColumn("Decimal", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();

        for (uint8_t i = 0; i < 32; ++i) {
            ImGui::TableNextRow();
            const bool changed = (static_cast<int>(i) == emu.last_changed_reg);
            if (changed) {
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, IM_COL32(45, 110, 60, 180));
            }

            const uint32_t val = emu.cpu.get_reg(i);
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("x%u", i);
            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(kAbiNames[i]);
            ImGui::TableSetColumnIndex(2);
            ImGui::Text("0x%08X", val);
            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%d", static_cast<int32_t>(val));
        }
        ImGui::EndTable();
    }
    ImGui::EndChild();

    ImGui::SameLine();

    ImGui::BeginChild("RightPane", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);

    ImGui::BeginChild("CodePane", ImVec2(0.0f, ImGui::GetContentRegionAvail().y * 0.58f), ImGuiChildFlags_Borders);
    ImGui::TextUnformatted("Program memory ('round PC)");
    ImGui::Separator();

    const uint32_t current_pc = emu.cpu.pc();
    const uint32_t start_addr = (current_pc >= kRamBase + 16U) ? (current_pc - 16U) : kRamBase;

    for (uint32_t offset = 0; offset < 64U; offset += 4U) {
        const uint32_t addr = start_addr + offset;
        const bool is_pc = (addr == current_pc);
        try {
            const uint32_t word = emu.bus.load32(addr);
            if (is_pc) {
                ImGui::TextColored(ImVec4(0.3f, 0.95f, 0.45f, 1.0f),
                                   "-> 0x%08X :  0x%08X", addr, word);
            } else {
                ImGui::Text("   0x%08X :  0x%08X", addr, word);
            }
        } catch (...) {
            ImGui::TextDisabled("   0x%08X :  <unmapped>", addr);
        }
    }
    ImGui::EndChild();

    ImGui::BeginChild("UartPane", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    ImGui::TextUnformatted("UART console (MMIO 0x10000000)");
    ImGui::SameLine();
    if (ImGui::SmallButton("Clear")) {
        emu.uart.clear_history();
    }
    ImGui::Separator();
    ImGui::TextWrapped("%s", emu.uart.tx_history().c_str());
    ImGui::EndChild();

    ImGui::EndChild();
    ImGui::End();
}

} 

int main() {
    if (!glfwInit()) {
        std::cerr << "Error init GLFW\n";
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1180, 760, "RISC-V RV32I Architectural Simulator", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // VSync

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    EmulatorState emu;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        if (emu.running && !emu.halted) {
            for (int i = 0; i < emu.steps_per_frame && !emu.halted; ++i) {
                emu.step_once();
            }
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        render_ui(emu);

        ImGui::Render();
        int display_w = 0, display_h = 0;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.10f, 0.11f, 0.13f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}