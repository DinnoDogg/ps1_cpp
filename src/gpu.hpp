#ifndef GPU_HPP
#define GPU_HPP

#include <cstdint>
#include <array>

#include "memory.hpp"

class Gpu {
    private:
        enum class CommandType {
            Misc, Polygon, Line, Rectangle, 
            VramVramBlit, CpuVramBlit, VramCpuBlit, Environment 
        }; 

        std::array<uint16_t, 0x80000> m_vram = {};

        struct {
            std::array<uint32_t, 0x10> buffer = {};
            unsigned int head = 0, tail = 0, size = 0;
        } m_gp0_buffer;

        uint32_t m_command_word = 0;

        int m_pending_words = 0;
        bool m_command_running = false;

        uint32_t pop_gp0_buffer();
        void push_gp0_buffer(uint32_t data);

        void write_gp0(uint32_t data);

        int get_pending(uint32_t command);

        void run_command(uint32_t command);
        void draw_rectangle(uint32_t command);

        friend class Ps1;

    public:
        uint32_t read(uint32_t address, MemoryWidth width);
        void write(uint32_t address, uint32_t data, MemoryWidth width);
};

#endif