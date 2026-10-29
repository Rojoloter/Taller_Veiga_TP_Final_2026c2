#ifndef GAME_LOOP_H
#define GAME_LOOP_H

#include <chrono>

#include "client_protocol.h"
#include "connection.h"
#include "game_state.h"
#include "game_view.h"
#include "input_handler.h"
#include "lobby.h"

// Fase de partida del cliente. En cada frame:
//   1. traduce el parser del jugador a comandos para el server,
//   2. aplica al GameState los eventos que llegaron del server,
//   3. dibuja el GameState,
//   4. espera hasta el próximo frame.
// El cliente no toma decisiones de juego: solo dibuja lo que dice el server.
class GameLoop {
    static constexpr std::chrono::milliseconds FRAME_DURATION{16};  // ~60 FPS

    Connection conexion;
    GameState partida;
    GameView imagen;
    InputHandler parser;
    bool running = true;

    void handle_input();
    void process_server_events();

public:
    // `protocol` ya tiene que estar unido a una partida (pasó por el Lobby).
    GameLoop(ClientProtocol& protocol, const LobbyResult& resultado);

    // Corre hasta que el jugador cierra el juego o el server cierra la
    // conexión (en ese caso se lo avisa al jugador antes de volver).
    void run();

    GameLoop(const GameLoop&) = delete;
    GameLoop& operator=(const GameLoop&) = delete;
};

#endif
