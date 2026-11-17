#include "game_loop.h"

#include <thread>

#include "settings/audio_mixer.h"

GameLoop::GameLoop(ClientProtocol& protocol, const LobbyResult& resultado):
        conexion(protocol),
        partida(resultado.mi_id),
        imagen("TP Final - Código de invitación: " + resultado.codigo),
        panel(GameView::ANCHO, GameView::ALTO, audio, resultado.codigo) {
    apply_audio_settings(audio);
}

void GameLoop::run() {
    using clock = std::chrono::steady_clock;
    auto next_frame = clock::now();

    while (running && conexion.is_connected()) {
        handle_input();
        send_movement();
        process_server_events();
        imagen.render(partida, panel);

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
        } else if (parser.is_settings_toggle(event)) {
            panel.toggle();
            // Con el panel abierto no llegan las teclas soltadas: si no se
            // olvidan ahora, el personaje seguiría caminando solo.
            caminata.clear();
        } else if (panel.is_open()) {
            handle_panel_event(event);
        } else if (auto direccion = parser.pressed_direction(event)) {
            caminata.press(*direccion);
        } else if (auto soltada = parser.released_direction(event)) {
            caminata.release(*soltada);
        } else if (auto slot = parser.slot_selected(event)) {
            partida.select_slot(*slot);
        } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
            handle_click(event.button.x, event.button.y);
        } else if (auto cmd = parser.to_command(event)) {
            conexion.send(*cmd);
        }
    }
}

void GameLoop::handle_click(int x, int y) {
    if (auto slot = imagen.slot_at(x, y)) {
        partida.select_slot(*slot);
        return;
    }
    // Click en el mapa: usar el objeto elegido sobre esa baldosa. Si está lejos
    // o el objeto no sirve ahí, el server lo ignora.
    const auto slot_elegido = static_cast<uint8_t>(partida.get_selected_slot());
    conexion.send(UseItemCommand{slot_elegido, imagen.tile_at(x, y)});
}

void GameLoop::send_movement() {
    if (auto direccion = caminata.update(SDL_GetTicks())) {
        conexion.send(MoveCommand{*direccion});
    }
}

void GameLoop::handle_panel_event(const SDL_Event& event) {
    // Con SetLogicalSize, SDL ya da las coordenadas del mouse en la vista lógica
    // (aunque la ventana esté agrandada), que es en la que está el panel.
    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
        do_panel_action(panel.mouse_down(event.button.x, event.button.y));
    } else if (event.type == SDL_MOUSEMOTION) {
        do_panel_action(panel.mouse_move(event.motion.x, event.motion.y));
    } else if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) {
        panel.mouse_up();
    }
}

void GameLoop::do_panel_action(PanelAction accion) {
    switch (accion) {
        case PanelAction::VOLUME_CHANGED:
            apply_audio_settings(audio);
            break;
        case PanelAction::COPY_CODE:
            SDL_SetClipboardText(panel.get_code().c_str());
            break;
        case PanelAction::QUIT:
            running = false;  // Cierre prolijo: se corta la conexión y se joinean los hilos.
            break;
        case PanelAction::NONE:
            break;
    }
}

void GameLoop::process_server_events() {
    while (auto msg = conexion.try_pop_event()) {
        partida.update(*msg);
    }
}
