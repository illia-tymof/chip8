#ifndef CHIP8_H
#define CHIP8_H

#include <array>
#include <cstdint>
#include <fstream>
#include <ios>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "timer.h"

class Chip8
{
public:
    Chip8()
    {
    }

    bool loadROM(const std::string& path);
    bool cycle();

    static inline constexpr std::uint16_t s_romAdress { 0x200 };
    static inline constexpr int displayW { 64 };
    static inline constexpr int displayH { 32 };

    const std::array<bool, displayW * displayH>& getDisplay() const { return display; }
    std::array<bool, 16>& getKeyboard() { return keyboard; }
    std::uint8_t getSoundTimer() const { return ST; }

private:
    bool sumxy(std::uint8_t& Vx, std::uint8_t Vy);
    bool displayxyn(std::uint8_t& Vx, std::uint8_t& Vy, std::uint16_t n);
    bool setFromKey(std::uint8_t& Vx);

    std::uint64_t frameCount {};
    std::uint64_t drawFrame {};
    std::random_device randomSeed {};
    std::mt19937 mt { randomSeed() };

    std::array<std::uint8_t, 4096> RAM {
        0xF0, 0x90, 0x90, 0x90, 0xF0, /* 0 */
        0x20, 0x60, 0x20, 0x20, 0x70, /* 1 */
        0xF0, 0x10, 0xF0, 0x80, 0xF0, /* 2 */
        0xF0, 0x10, 0xF0, 0x10, 0xF0, /* 3 */
        0x90, 0x90, 0xF0, 0x10, 0x10, /* 4 */
        0xF0, 0x80, 0xF0, 0x10, 0xF0, /* 5 */
        0xF0, 0x80, 0xF0, 0x90, 0xF0, /* 6 */
        0xF0, 0x10, 0x20, 0x40, 0x40, /* 7 */
        0xF0, 0x90, 0xF0, 0x90, 0xF0, /* 8 */
        0xF0, 0x90, 0xF0, 0x10, 0xF0, /* 9 */
        0xF0, 0x90, 0xF0, 0x90, 0x90, /* A */
        0xE0, 0x90, 0xE0, 0x90, 0xE0, /* B */
        0xF0, 0x80, 0x80, 0x80, 0xF0, /* C */
        0xE0, 0x90, 0x90, 0x90, 0xE0, /* D */
        0xF0, 0x80, 0xF0, 0x80, 0xF0, /* E */
        0xF0, 0x80, 0xF0, 0x80, 0x80  /* F */
    
    }; /* Initialized with sprites of numbers (0-F) */
    std::array<std::uint16_t, 16> stack {};
    std::array<std::uint8_t, 16> registers {};
    std::array<bool, displayW * displayH> display {};
    std::array<bool, 16> keyboard {};

    std::uint16_t I {};               /* I register, generally used to store memory */
    std::uint16_t PC { s_romAdress }; /* Program Counter, used to store the currently executing address (starts after interpreter area) */
    std::uint8_t DT {};               /* Delay Timer */
    std::uint8_t ST {};               /* Sound Timer */
    std::uint8_t SP {};               /* Stack Pointer */

    std::int8_t key { -1 }; /* key from 0xF.0A */
    bool waitingForVBlank { false };

    Timer timer {};
    double lastTimerTick {};
};

#endif