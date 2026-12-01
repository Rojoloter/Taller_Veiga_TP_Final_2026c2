#ifndef SDL_SUBSYSTEM_H
#define SDL_SUBSYSTEM_H

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

// Prende una parte de SDL (video, audio...) mientras vive, y al destruirse
// apaga solo esa parte. A diferencia de SDL2pp::SDL, no llama a SDL_Quit(): así
// la ventana del juego puede cerrarse sin cortar el audio, que vive más
// (suena desde el lobby).
class SdlSubsystem {
    Uint32 partes;

public:
    // Lanza SDL2pp::Exception si no se puede prender.
    explicit SdlSubsystem(Uint32 partes): partes(partes) {
        if (SDL_InitSubSystem(partes) != 0) {
            throw SDL2pp::Exception("SDL_InitSubSystem");
        }
    }
    ~SdlSubsystem() { SDL_QuitSubSystem(partes); }

    SdlSubsystem(const SdlSubsystem&) = delete;
    SdlSubsystem& operator=(const SdlSubsystem&) = delete;
};

#endif
