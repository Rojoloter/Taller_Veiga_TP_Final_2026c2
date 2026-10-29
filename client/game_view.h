#ifndef GAME_VIEW_H
#define GAME_VIEW_H

#include <string>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "game_state.h"

// Ventana SDL de la partida: dibuja el GameState.
class GameView {
    SDL2pp::SDL sdl;
    SDL2pp::Window window;
    SDL2pp::Renderer renderer;

public:
    static constexpr int ANCHO = 640;
    static constexpr int ALTO = 480;
    static constexpr int TAM_JUGADOR = 32;

    explicit GameView(const std::string& title);

    void render(const GameState& partida);

    // Muestra un cuadro de mensaje modal sobre la ventana del juego.
    void show_message(const std::string& title, const std::string& text);

    GameView(const GameView&) = delete;
    GameView& operator=(const GameView&) = delete;
};

#endif
