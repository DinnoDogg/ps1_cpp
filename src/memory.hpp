#ifndef MEMORY_HPP
#define MEMORY_HPP

#include <cstdint>
#include <cstddef>
#include <array>
#include <span>

constexpr int ps1_ram_size = 0x200000, ps1_bios_size = 0x80000;

enum class MemoryWidth {
    Byte, Halfword, Word
};

template <std::size_t N>
class Memory {
    protected:
        std::array<uint8_t, N> m_memory = {};

    public:
        uint32_t read(uint32_t address, MemoryWidth width);
        void write(uint32_t address, uint32_t data, MemoryWidth width);

        void load_from(std::span<const uint8_t> data);

        uint8_t& operator[](uint32_t index);

        Memory(std::span<const uint8_t> data);
        Memory();
};

template <std::size_t N>
uint32_t Memory<N>::read(uint32_t address, MemoryWidth width) {
    uint32_t result = m_memory[address];

    switch (width) {
        case MemoryWidth::Byte:
            break;

        case MemoryWidth::Halfword:
            result |= m_memory[address + 1] << 8;
            break;

        case MemoryWidth::Word:
            result |= (m_memory[address + 3] << 24) 
            | (m_memory[address + 2] << 16) 
            | (m_memory[address + 1] << 8);

            break;
    }

    return result;
}

template <std::size_t N>
void Memory<N>::write(uint32_t address, uint32_t data, MemoryWidth width) {
    m_memory[address] = data & 0xFF;

    switch (width) {
        case MemoryWidth::Byte:
            break;

        case MemoryWidth::Halfword:
            m_memory[address + 1] = (data >> 8) & 0xFF;
            break;

        case MemoryWidth::Word:
            m_memory[address + 3] = (data >> 24) & 0xFF;
            m_memory[address + 2] = (data >> 16) & 0xFF;
            m_memory[address + 1] = (data >> 8) & 0xFF;
            break;
    }
}

template <std::size_t N>
void Memory<N>::load_from(std::span<const uint8_t> data) {
    if (data.size() > N) {
        return;
    }

    for (int i = 0; i < data.size(); i++) {
        m_memory[i] = data[i];
    }
}

template <std::size_t N>
uint8_t& Memory<N>::operator[](uint32_t index) {
    return m_memory[index];
}

template <std::size_t N>
Memory<N>::Memory(std::span<const uint8_t> data) {
    load_from(data);
}

template <std::size_t N>
Memory<N>::Memory() {

}

#endif