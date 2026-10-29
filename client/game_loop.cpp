#include "game_loop.h"

#include <thread>

GameLoop::GameLoop(ClientProtocol& protocol, const LobbyResult& resultado):
        conexion(protocol),
        partida(resultado.mi_id),
        imagen("TP Final - Código de invitación: " + resultado.codigo) {}

void GameLoop::run() {
    using clock = std::chrono::steady_clock;
    auto next_frame = clock::now();

    while (running && conexion.is_connected()) {
        handle_input();
        process_server_events();
        imagen.render(partida);

        next_frame += FRAME_DURATION;
        const auto now = clock::now();
        if (next_frame < now) {
            // Nos atrasamos: no se intenta recuperar los frames perdidos.
            next_frame = now;
        }
        std::this_thread::sleep_until(next_frame);
    }

    if (!conexion.is_connected()) {
        imagen.show_message("Desconectado", "Se perdió la conexión con el servidor.");
    }
}

void GameLoop::handle_input() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (parser.is_quit(event)) {
            running = false;
        } else if (auto cmd = parser.to_command(event)) {
            conexion.send(*cmd);
        }
    }
}

void GameLoop::process_server_events() {
    while (auto msg = conexion.try_pop_event()) {
        partida.update(*msg);
    }
}
