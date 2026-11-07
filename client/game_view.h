#ifndef GAME_VIEW_H
#define GAME_VIEW_H

#include <string>
#include <map>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "game_state.h"
#include "character_paint.h"
// Ventana SDL de la partida: dibuja el GameState.
class GameView {
    static constexpr Uint32 CORRER_MS = 250;
    static constexpr Uint32 FRAME_REPOSO_MS = 120;
    static constexpr Uint32 FRAME_CORRER_MS = 80;
    // Los sprites se agrandan para que el personaje ocupe una baldosa.
    static constexpr int ESCALA_PERSONAJE = 2;

    // Lo que hace falta recordar de cada jugador para animarlo: el server solo
   // manda posiciones
    struct Pose {
        Position ultima_pos;
        Uint32 corre_hasta;  
        bool espejado;      
    };
    
    SDL2pp::SDL sdl;
    SDL2pp::Window window;
    SDL2pp::Renderer renderer;
    CharacterPainter pintor;
   std::map<PlayerId, Pose> poses;

    // Olvida la pose de los jugadores que ya no están en la partida.
    void forget_missing_players(const GameState& partida);
    // Actualiza y devuelve la pose del jugador según su posición actual.
    const Pose& update_pose(PlayerId id, const Position& pos, Uint32 ahora);
    void draw_player(const GameState& partida, PlayerId id, const Position& pos, Uint32 ahora);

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
