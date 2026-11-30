#include <print>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "ps1.hpp"
#include "memory.hpp"

Ps1::Ps1(std::span<const uint8_t> bios_buffer) :
    m_bios (bios_buffer),
    m_cpu (m_ram, m_bios, m_gpu)
{
    std::println("sussy {:X}", m_bios.read(0, MemoryWidth::Word));
}

void Ps1::reset() {
    m_cpu.reset();
}

void Ps1::load_exe(std::span<const uint8_t> exe_buffer) {
    constexpr uint32_t pc_target = 0x80030000;

    if (exe_buffer.size() < 0x800) {
        std::println("Attempt to load invalid exe.");
        return;
    }

    m_cpu.reset();

    while (m_cpu.m_registers.pc != pc_target) {
        step_cpu();
    }

    auto get_word = [](uint32_t index, std::span<const uint8_t>& buffer) {
        return (buffer[index + 3] << 24) 
        | (buffer[index + 2] << 16) 
        | (buffer[index + 1] << 8) 
        | buffer[index]; 
    };

    uint32_t initial_pc = get_word(0x10, exe_buffer);
    uint32_t initial_r28 = get_word(0x14, exe_buffer);
    uint32_t exe_ram_address = get_word(0x18, exe_buffer);
    uint32_t exe_size = get_word(0x1C, exe_buffer);
    uint32_t initial_sp = get_word(0x30, exe_buffer);

    m_cpu.m_registers.reg[28] = initial_r28;

    if (initial_sp != 0) {
        m_cpu.m_registers.reg[29] = initial_sp;
        m_cpu.m_registers.reg[30] = initial_sp;
    }

    m_cpu.m_registers.pc = initial_pc;

    std::println("initial pc {}", initial_pc);
    
    std::println("fdfd {}", exe_buffer[0]);

    for (int i = 0; i < exe_size; i++) {
        uint32_t ram_addr = (exe_ram_address + i) & 0x1FFFFFFF;
        uint32_t buffer_index = (0x800 + i);

        m_ram[ram_addr] = exe_buffer[buffer_index];
    }
}

Cpu::ReadOnlyState Ps1::get_cpu_state() {
    return m_cpu.get_state();
}

const std::array<uint16_t, 0x80000>& Ps1::get_vram() {
    return m_gpu.m_vram;
}

void Ps1::step_cpu() {
    m_cpu.run_instruction();

    uint32_t pc = m_cpu.m_registers.pc & 0x1FFFFFFF;

    if ((pc == 0xA0 && m_cpu.m_registers.reg[9] == 0x3C) || (pc == 0xB0 && m_cpu.m_registers.reg[9] == 0x3D)) {
        char c = static_cast<char>(m_cpu.m_registers.reg[4]);
        std::print("{}", c);
    }
}

void Ps1::run_frame() {
    int elapsed = 0;

    while (elapsed <= m_cycles_per_frame) {
        step_cpu();
        elapsed += 2;
    }
}