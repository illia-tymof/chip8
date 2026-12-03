#include <array>

#include "chip8.h"

#include "graphic_layer.h"

int main()
{
    std::string file { "" }; /* insert ROM file here (e.g. my-awasome-game.ch8) */
    std::string soundPath { "media/beep.wav" };
    Uint32 pixelOn { 0x00FFB000 };
    Uint32 pixelOff { 0x00B37700 };

    if (!Graphic::init(Graphic::Init::init_sdl | Graphic::Init::init_img | Graphic::Init::init_mix))
    {
        std::cout << "Init failed\n";
        return 1;
    }

    else
    {
        Graphic::Window window {};
        window.create("CHIP-8", 1280, 640);
        Graphic::Renderer renderer {};
        renderer.create(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

        Graphic::Texture screen {};
        screen.create(renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, Chip8::displayW, Chip8::displayH);

        Graphic::Sound beep {};
        beep.load(soundPath, false);

        std::array<SDL_Scancode, 16> keycode {
            SDL_SCANCODE_X, SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3,
            SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_A,
            SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_Z, SDL_SCANCODE_C,
            SDL_SCANCODE_4, SDL_SCANCODE_R, SDL_SCANCODE_F, SDL_SCANCODE_V
        };

        Chip8 chip {};
        chip.loadROM(file);

        std::array<bool, 16>& keyboard { chip.getKeyboard() };
        std::array<bool, Chip8::displayW * Chip8::displayH> display {};
        std::array<Uint32, Chip8::displayW * Chip8::displayH> pixels {};
        std::uint8_t soundTimer {};

        bool beeping { false };
        bool running { true };
        SDL_Event e;
        while(running)
        {

            while(SDL_PollEvent(&e))
            {
                if (e.type == SDL_QUIT)
                {
                    running = false;
                }
            }

            const Uint8* keys { SDL_GetKeyboardState(nullptr) };
            for (std::size_t i {}; i < keyboard.size(); ++ i)
            {
                keyboard[i] = keys[keycode[i]];
            }

            for (int i {}; i < 10; ++i)
            {
                if (!chip.cycle())
                {
                    running = false;
                    std::cerr << "Shut emulator down\n";
                    break;
                }
            }

            if (!beeping && chip.getSoundTimer())
            {
                beep.play(-1);
                beeping = true;
            }

            if (beeping && !chip.getSoundTimer())
            {
                beep.stop();
                beeping = false;
            }
            display = chip.getDisplay();

            for (std::size_t i {}; i < pixels.size(); ++i)
            {
                pixels[i] = (display[i]) ? pixelOn : pixelOff;
            }

            screen.update(&pixels);

            renderer.setColor(0, 0, 0, 0);
            renderer.clear();
            renderer.copy(screen, 0, 0, window.getWidth(), window.getHeight());
            renderer.present();

            if (soundTimer)
            {
                beep.play(0);
            }
        }
    }

    Graphic::quit();
    return 0;
}