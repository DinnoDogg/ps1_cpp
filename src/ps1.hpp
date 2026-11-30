#ifndef PS1_HPP
#define PS1_HPP

#include "memory.hpp"
#include "cpu.hpp"
#include "gpu.hpp"

class Ps1 {
    private:
        static constexpr int m_cycles_per_frame = 566108;

        Memory<ps1_ram_size> m_ram;
        Memory<ps1_bios_size> m_bios;

        Cpu m_cpu;
        Gpu m_gpu;

        void step_cpu();

    public:
        Ps1(std::span<const uint8_t> bios_buffer);
        
        void load_exe(std::span<const uint8_t> exe_buffer);
        Cpu::ReadOnlyState get_cpu_state();

        const std::array<uint16_t, 0x80000>& get_vram();

        void reset();
        void run_frame();
};

#endif