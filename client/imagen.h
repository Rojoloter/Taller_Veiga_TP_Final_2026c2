#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>
#include "partida.h"

class Imagen {
    SDL2pp::SDL sdl;           
    SDL2pp::Window window;
    SDL2pp::Renderer renderer;

public:
    static constexpr int ANCHO = 640;
    static constexpr int ALTO = 480;
    static constexpr int TAM_JUGADOR = 32;

    Imagen();
    Imagen(const Imagen&) = delete;
    Imagen& operator=(const Imagen&) = delete;

    void render(const Partida& partida);
};
