#include "chip8.h"

bool Chip8::sumxy(std::uint8_t& Vx, std::uint8_t Vy)
{
    int sum { static_cast<int>(Vx) + static_cast<int>(Vy) };
    Vx = static_cast<std::uint8_t>(sum);

    return sum > 0xFF;
}

bool Chip8::displayxyn(std::uint8_t& Vx, std::uint8_t& Vy, std::uint16_t n)
{
    bool collision { false };
    std::vector<uint8_t> sprite {};
    for (std::size_t i { I }; i < I + n; ++i)
    {
        sprite.push_back(RAM[i]);
    }

    std::uint8_t pixelX { static_cast<std::uint8_t>(Vx % displayW) };
    std::uint8_t pixelY { static_cast<std::uint8_t>(Vy % displayH) };

    for (std::size_t sy {}; sy < sprite.size(); ++sy)
    {
        for (int sx {}; sx < 8; ++sx)
        {
            if ((pixelX + sx) < displayW && (pixelY + sy) < displayH)
            {
                std::size_t index { static_cast<std::size_t>((pixelX + sx) + (pixelY + sy) * displayW) };
                bool oldPixel { display[index] };
                display[index] ^= ((sprite[sy] >> (7 - sx)) & 0x01);
                if (oldPixel == 1 && display[index] == 0)
                {
                    collision = true;
                }
            }
        }
    }

    return collision;
}

bool Chip8::setFromKey(std::uint8_t& Vx)
{
    if (key != -1 && !keyboard[key])
    {
        Vx = key;
        key = -1;
        std::cout << "Fx0A key: " << static_cast<int>(Vx) << '\n';
        return true;
    }

    for (std::size_t i {}; i < keyboard.size(); ++i)
    {
        if (keyboard[i] && key == -1)
        {
            key = i;
            break;
        }
    }

    return false;
}

bool Chip8::loadROM(const std::string& path)
{
    std::ifstream file (path, std::ios::binary | std::ios::ate);

    if (!file.is_open())
    {
        std::cerr << "Can't open ROM\n";
        return false;
    }

    auto size { file.tellg() };

    if (size < 0 || static_cast<std::size_t>(size) > RAM.size() - s_romAdress)
    {
        std::cerr << "Too big ROM\n";
        return false;
    }

    file.seekg(0);
    if(!file.read(reinterpret_cast<char*>(RAM.begin() + s_romAdress), static_cast<std::streamsize>(size)))
    {
        std::cerr << "Can't read ROM\n";
        return false;
    }

    return true;
}

bool Chip8::cycle()
{
    bool succeed { true };
    if (static_cast<std::size_t>(PC + 1) >= RAM.size())
    {
        std::cerr << "PC overflow\n";
        succeed = false;
        return succeed;
    }
    std::uint16_t code { static_cast<std::uint16_t>(RAM[PC] << 8 | RAM[PC+1]) };
    PC += 2;

    double deltaTime { timer.elapsed() - lastTimerTick };
    if (deltaTime > 1.0)
    {
        deltaTime = 1.0;
    }
    while (deltaTime >= 1.0 / 60.0)
    {
        if (DT != 0)
        {
            --DT;
        }

        if (ST != 0)
        {
            --ST;
        }
        ++frameCount;
        deltaTime -= 1.0 / 60.0;
        lastTimerTick += 1.0 / 60.0;
    }

    if (waitingForVBlank)
    {
        if (drawFrame == frameCount)
        {
            PC -= 2;
            return succeed;
        }
        waitingForVBlank = false;
    }

    /* masks */
    std::uint16_t group { static_cast<std::uint16_t>((code & 0xF000) >> 12) };
    std::uint16_t addr { static_cast<std::uint16_t>(code & 0x0FFF) };
    std::uint16_t nibble { static_cast<std::uint16_t>(code & 0x000F) };
    std::uint16_t x { static_cast<std::uint16_t>((code & 0x0F00) >> 8) };
    std::uint16_t y { static_cast<std::uint16_t>((code & 0x00F0) >> 4) };
    std::uint16_t byte { static_cast<std::uint16_t>(code & 0x00FF) };

    /* registers */
    std::uint8_t& Vx { registers[x] };
    std::uint8_t& Vy { registers[y] };
    std::uint8_t& VF { registers[0xF] };

    switch (group)
    {
    case 0x0:
        switch (byte)
        {
        case 0xE0: /* CLS */
            display.fill(0);
            break;

        case 0xEE: /* RET */
            PC = stack[SP--];
            break;

        default: succeed = false;
        }
        break;

    case 0x1: /* JP addr */
        PC = addr;
        break;

    case 0x2: /* CALL addr */
        stack[++SP] = PC;
        PC = addr;
        break;

    case 0x3: /* SE Vx, byte*/
        if (Vx == byte)
        {
            PC += 2;
        }
        break;

    case 0x4: /*SNE Vx, byte*/
        if (Vx != byte)
        {
            PC += 2;
        }
        break;

    case 0x5: /* SE Vx, Vy */
        if (Vx == Vy)
        {
            PC += 2;
        }
        break;

    case 0x6: /* LD Vx, byte */
        Vx = byte;
        break;

    case 0x7: /* ADD Vx, byte */
        Vx += byte;
        break;

    case 0x8:
        switch (nibble)
        {
        case 0x0: /* LD Vx, Vy */
            Vx = Vy;
            break;

        case 0x1: /* OR Vx, Vy */
            Vx |= Vy;
            VF = 0;
            break;

        case 0x2: /* AND Vx, Vy */
            Vx &= Vy;
            VF = 0;
            break;

        case 0x3: /* XOR Vx, Vy */
            Vx ^= Vy;
            VF = 0;
            break;

        case 0x4: /* ADD Vx, Vy */
            VF = sumxy(Vx, Vy);
            break;

        case 0x5: /* SUB Vx, Vy */
        {
            bool borrow { Vx < Vy };
            Vx -= Vy;
            VF = !borrow;
            break;
        }

        case 0x6: /* SHR Vx {, Vy} */
        {
            Vx = Vy;
            bool carry { static_cast<bool>(Vx & 0x0001) };
            Vx /= 2;
            VF = carry;
            break;
        }

        case 0x7: /* SUBN Vx, Vy */
        {
            bool borrow { Vy < Vx };
            Vx = Vy - Vx;
            VF = !borrow;
            break;
        }

        case 0xE: /* SHL Vx {, Vy} */
        {
            Vx = Vy;
            bool carry { static_cast<bool>(Vx >> 7) };
            Vx *= 2;
            VF = carry;
            break;
        }

        default: succeed = false;
        }
        break;

    case 0x9: /* SNE Vx, Vy */
        if (Vx != Vy)
        {
            PC += 2;
        }
        break;

    case 0xA: /* LD I, addr */
        I = addr;
        break;

    case 0xB: /* JP V0, addr */
        PC = registers[0x0] + addr;
        break;

    case 0xC: /* RND Vx, byte */
        Vx = byte & std::uniform_int_distribution { 0x00, 0xFF } (mt);
        break;

    case 0xD: /* DRW Vx, Vy, nibble */
        VF = displayxyn(Vx, Vy, nibble);
        drawFrame = frameCount;
        waitingForVBlank = true;
        break;

    case 0xE:
        switch (byte)
        {
        case 0x9E: /* SKP Vx */
            if (keyboard[Vx & 0xF])
            {
                PC += 2;
            }
            break;

        case 0xA1: /* SKNP Vx */
            if (!keyboard[Vx & 0xF])
            {
                PC += 2;
            }
            break;
        
        default: succeed = false;
        }
        break;

    case 0xF:
        switch (byte)
        {
        case 0x07: /* LD Vx, DT */
            Vx = DT;
            break;

        case 0x0A: /* LD Vx, K */
            if (!setFromKey(Vx))
            {
                PC -= 2;
            }
            break;

        case 0x15: /* LD DT, Vx */
            DT = Vx;
            break;

        case 0x18: /* LD ST, Vx */
            ST = Vx;
            break;

        case 0x1E: /* ADD I, Vx */
            I += Vx;
            break;

        case 0x29: /* LD F, Vx */
            I = 5 * (Vx & 0x0F);
            break;

        case 0x33: /* LD B, Vx */
            if (static_cast<std::size_t>(I + 2) >= RAM.size())
            {
                std::cerr << "I (" << I << ") is too big for 0xF.33 operation\n";
                succeed = false;
                break;
            }

            RAM[I] = Vx / 100;
            RAM[I + 1] = (Vx / 10) % 10;
            RAM[I + 2] = Vx % 10;
            break;

        case 0x55: /* LD [I], Vx */
            if (I + x >= RAM.size())
            {
                std::cerr << "I (" << I << ") is too big for 0xF.55 operation (with x = " << x << ")\n";
                succeed = false;
                break;
            }

            for (std::size_t i { I }; i <= I + x; ++i)
            {
                RAM[i] = registers[i - I];
            }
            I += x + 1;
            break;

        case 0x65: /* LD Vx, [I] */
            if (I + x >= RAM.size())
            {
                std::cerr << "I (" << I << ") is too big for 0xF.65 operation (with x = " << x << ")\n";
                succeed = false;
                break;
            }

            for (std::size_t i { I }; i <= I + x; ++i)
            {
                registers[i - I] = RAM[i];
            }
            I += x + 1;
            break;
        default: succeed = false;
        }
        break;

    default: succeed = false;
    }

  return succeed;
}