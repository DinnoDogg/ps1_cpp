#include <cstdint>
#include <print>

#include "memory.hpp"
#include "cpu.hpp"
#include "gpu.hpp"
#include "r3000.hpp"

Cpu::Cpu(Memory<ps1_ram_size>& ram, Memory<ps1_bios_size>& bios, Gpu& gpu) :
    R3000 (m_bus),
    m_bus (m_scratchpad, ram, bios, gpu)
{
    
}

Cpu::ReadOnlyState Cpu::get_state() {
    return {m_registers.reg, m_registers.pc, m_registers.hi, m_registers.lo};
}

uint32_t Cpu::get_physical_address(uint32_t address) {
    return address & 0x1FFFFFFF;
}

Cpu::CpuBus::CpuBus(Memory<m_scratchpad_size>& scratchpad, Memory<ps1_ram_size>& ram, Memory<ps1_bios_size>& bios, Gpu& gpu) :
    m_scratchpad (scratchpad),
    m_ram (ram),
    m_bios (bios),
    m_gpu (gpu)
{
    
}

uint32_t Cpu::CpuBus::read(uint32_t address, MemoryWidth width) {
    if (address < 0x1F000000) {
        return m_ram.read(address & 0x1FFFFF, width);
    }

    if (address > 0x1F7FFFFF && address < 0x1F801000) {
        return m_scratchpad.read(address & 0x3FF, width);
    }

    if (address == 0x1F801810 || address == 0x1F801814) {
        return m_gpu.read(address & 0x4, width);
    }

    if (address > 0x1FBFFFFF) {
        return m_bios.read(address & 0x7FFFF, width);
    }

    // std::println("Unimplimented read from {:X}", address);

    return 0;
}

void Cpu::CpuBus::write(uint32_t address, uint32_t data, MemoryWidth width) {
    if (address < 0x1F000000) {
        return m_ram.write(address & 0x1FFFFF, data, width);
    }

    if (address > 0x1F7FFFFF && address < 0x1F801000) {
        return m_scratchpad.write(address & 0x3FF, data, width);
    }

    if (address == 0x1F801810 || address == 0x1F801814) {
        return m_gpu.write(address & 0x4, data, width);
    }

    if (address > 0x1FBFFFFF) {
        return m_bios.write(address & 0x7FFFF, data, width);
    }
}