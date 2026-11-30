#ifndef CPU_HPP
#define CPU_HPP

#include <cstdint>

#include "r3000.hpp"
#include "memory.hpp"
#include "bus.hpp"

class Gpu;

class Cpu : public R3000 {
    private:
        static constexpr int m_scratchpad_size = 0x1024;

        class CpuBus : public Bus {
            private:
                Memory<m_scratchpad_size>& m_scratchpad;
                Memory<ps1_ram_size>& m_ram;
                Memory<ps1_bios_size>& m_bios;
                
                Gpu& m_gpu;

            public:
                uint32_t read(uint32_t address, MemoryWidth width) override;
                void write(uint32_t address, uint32_t data, MemoryWidth width) override;

                CpuBus(Memory<m_scratchpad_size>& scratchpad, Memory<ps1_ram_size>& ram, Memory<ps1_bios_size>& bios, Gpu& gpu);
        };

        CpuBus m_bus;

        //gte, dma, timers
        Memory<m_scratchpad_size> m_scratchpad;

        uint32_t get_physical_address(uint32_t address) override;

        friend class Ps1;

    public:
        struct ReadOnlyState {
            const std::array<uint32_t, 0x20>& reg;
            
            const uint32_t& pc;
            const uint32_t& hi;
            const uint32_t& lo;
        };

        Cpu(Memory<ps1_ram_size>& ram, Memory<ps1_bios_size>& bios, Gpu& gpu);
        ReadOnlyState get_state();
};

#endif