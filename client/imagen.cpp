#include "imagen.h"

Imagen::Imagen():
        sdl(SDL_INIT_VIDEO),
        window("TP Final", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
               ANCHO, ALTO, SDL_WINDOW_RESIZABLE),
        renderer(window, -1, SDL_RENDERER_ACCELERATED) {
    renderer.SetLogicalSize(ANCHO, ALTO);  
}

void Imagen::render(const Partida& partida) {
    renderer.SetDrawColor(30, 34, 40, 255);
    renderer.Clear();

    for (const auto& [id, pos]: partida.todos_jugadores()) {
        SDL2pp::Rect rect(pos.x * TAM_JUGADOR, pos.y * TAM_JUGADOR, TAM_JUGADOR, TAM_JUGADOR);
        renderer.SetDrawColor(70, 140, 220, 255);
        renderer.FillRect(rect);
        if (partida.mi_id() && *partida.mi_id() == id) {
            renderer.SetDrawColor(255, 255, 255, 255);
            renderer.DrawRect(rect);
        }
    }
    renderer.Present();
}
