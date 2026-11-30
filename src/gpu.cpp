#include <cstdint>
#include <array>
#include <print>

#include "gpu.hpp"
#include "memory.hpp"

uint32_t Gpu::read(uint32_t address, MemoryWidth width) {
    return 0x5E800000; //fix 
}

void Gpu::write(uint32_t address, uint32_t data, MemoryWidth width) {
    bool gp1 = address & 0x4;

    if (gp1) {
        //write gp1
        return;
    }

    write_gp0(data);
}

int Gpu::get_pending(uint32_t command) {
    uint8_t cmd = command >> 29;
    CommandType type = static_cast<CommandType>(cmd);

    switch (type) {
        case CommandType::Rectangle: {
            bool textured = (command >> 26) & 0x1;
            uint8_t size = (command >> 27) & 0x3;
            return textured + (!size) + 1;
        }

        default:
            return 0;
    }
}

uint32_t Gpu::pop_gp0_buffer() {
    if (m_gp0_buffer.size == 0) {
        return 0;
    }

    uint32_t result = m_gp0_buffer.buffer[m_gp0_buffer.head++];
    m_gp0_buffer.head &= 0xF;
    m_gp0_buffer.size--;

    return result;
}
void Gpu::push_gp0_buffer(uint32_t data) {
    if (m_gp0_buffer.size == 0x10) {
        return;
    }

    m_gp0_buffer.buffer[m_gp0_buffer.tail++] = data;
    m_gp0_buffer.tail &= 0xF;
    m_gp0_buffer.size++;
}

void Gpu::write_gp0(uint32_t data) {
    if (!m_command_running) {
        m_pending_words = get_pending(data);

        m_command_word = data;
        m_command_running = true;

        if (m_pending_words == 0) {
            run_command(data);
        }

        return;
    }

    push_gp0_buffer(data);

    if (m_gp0_buffer.size == m_pending_words) {
        run_command(m_command_word);   
    }
}

void Gpu::run_command(uint32_t command) {
    uint8_t cmd = command >> 29;
    CommandType type = static_cast<CommandType>(cmd);

    switch (type) {
        case CommandType::Rectangle: draw_rectangle(command); break;
        default: break;
    }

    m_command_running = false;
}

void Gpu::draw_rectangle(uint32_t command) {
    constexpr std::array<int, 3> size_lookup = {1, 8, 16};

    bool textured = (command >> 26) & 0x1;
    uint8_t size = (command >> 27) & 0x3;

    uint32_t vertex = pop_gp0_buffer();

    int start_x = vertex & 0xFFFF;
    int start_y = vertex >> 16;

    int height = 0, width = 0;

    int r = command & 0xFF, g = (command >> 8) & 0xFF, b = (command >> 16) & 0xFF;

    r >>= 3;
    g >>= 3;
    b >>= 3;

    uint16_t color = (r << 10) | (g << 5) | b;

    if (textured) {
        pop_gp0_buffer(); //handle texture
    }

    if (size == 0) {
        uint32_t s = pop_gp0_buffer();
        width = s & 0x3FF;
        height = (s >> 16) & 0x1FF; 
    }

    else {
        width = size_lookup[size - 1];
        height = width;
    }

    if (!height || !width) {
        return;
    }

    start_x &= 0x1FF;
    start_y &= 0x3FF;

    // std::println("rectan width: {} height: {}, start x: {}, start y: {} textured: {}", width, height, start_x, start_y, textured);

    for (int y = start_y; y < start_y + height; y++) {
        for (int x = start_x; x < start_x + width; x++) {
            //handle things
            //todo put_pixel()

            int vram_index = (y << 0xA) + x;
            // vram_index &= 0x7FFFF;
            m_vram[vram_index] = color;
        }
    }
}