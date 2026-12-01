#include "game_loop.h"

#include <set>
#include <thread>
#include <variant>

#include "../../common/messages/commands.h"
#include "../../common/messages/types.h"
#include "../../common/messages/world_events.h"
#include "../audio/audio_tracks.h"
#include "../character/character_strips.h"

GameLoop::GameLoop(ClientProtocol& protocol, const LobbyResult& resultado, AudioPlayer& audio):
        conexion(protocol),
        partida(resultado.mi_id),
        imagen("Stardew Taller"),
        audio(audio),
        panel(GameView::ANCHO, GameView::ALTO, audio.settings(), resultado.codigo),
        fin_dia(GameView::ANCHO, GameView::ALTO),
        regalo(GameView::ANCHO, GameView::ALTO),
        cofre(GameView::ANCHO, GameView::ALTO - HotbarView::TAM_SLOT - HotbarView::MARGEN_BARRA),
        felicitacion(GameView::ANCHO, GameView::ALTO),
        controles(GameView::ANCHO, GameView::ALTO) {
    // SDL arranca recibiendo texto (SDL_TEXTINPUT): solo hace falta con el chat abierto.
    SDL_StopTextInput();
}

void GameLoop::run() {
    using clock = std::chrono::steady_clock;
    auto next_frame = clock::now();

    while (running && conexion.is_connected()) {
        handle_input();
        send_movement();
        process_server_events();
        update_music();
        imagen.render(partida, panel, fin_dia, regalo, cofre, felicitacion, chat, mapa_general,
                      controles, recolecciones.active(SDL_GetTicks()));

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
        } else if (partida.is_game_completed_shown()) {
            handle_game_completed_event(event);  // El cartel de fin del juego, encima de todo.
        } else if (controles.is_open()) {
            handle_controls_event(event);
        } else if (parser.is_settings_toggle(event) && mapa_general.is_open()) {
            mapa_general.close();  // ESC con el mapa abierto lo cierra.
        } else if (parser.is_settings_toggle(event) && chat.is_open()) {
            close_chat();  // ESC con el chat abierto lo cierra, no abre la configuración.
        } else if (parser.is_settings_toggle(event) && partida.get_open_chest()) {
            close_chest();  // ESC con el cofre abierto lo cierra.
        } else if (parser.is_settings_toggle(event)) {
            panel.toggle();
            // Con el panel abierto no llegan las teclas soltadas: si no se
            // olvidan ahora, el personaje seguiría caminando solo.
            caminata.clear();
        } else if (panel.is_open()) {
            handle_panel_event(event);
        } else if (partida.is_waiting_ok()) {
            if (chat.is_open()) {
                close_chat();
            }
            handle_day_end_event(event);
        } else if (chat.is_open() && (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP ||
                                      event.type == SDL_TEXTINPUT)) {
            handle_chat_event(event);
        } else if (parser.is_chat_key(event)) {
            open_chat();
        } else if (parser.is_map_toggle(event)) {
            mapa_general.toggle();
        } else if (parser.is_controls_toggle(event)) {
            open_controls();
        } else if (partida.get_open_chest() && event.type == SDL_MOUSEBUTTONDOWN) {
            // Con el cofre abierto, los clicks son para pasar cosas (el teclado
            // sigue: si el jugador se aleja, el server lo cierra).
            if (event.button.button == SDL_BUTTON_LEFT) {
                handle_chest_click(event.button.x, event.button.y);
            }
        } else if (partida.get_gift_offer() && event.type == SDL_MOUSEBUTTONDOWN) {
            // Con un regalo esperando respuesta, los clicks van al cartel (el
            // teclado sigue: se puede caminar y chatear mientras se decide).
            handle_gift_click(event.button.x, event.button.y);
        } else if (mapa_general.is_open() && event.type == SDL_MOUSEBUTTONDOWN) {
            // Con el mapa abierto, los clicks no llegan al mundo de abajo.
        } else if (auto direccion = parser.pressed_direction(event)) {
            caminata.press(*direccion);
        } else if (auto soltada = parser.released_direction(event)) {
            caminata.release(*soltada);
        } else if (auto slot = parser.slot_selected(event)) {
            partida.select_slot(*slot);
        } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
            handle_click(event.button.x, event.button.y);
        } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_RIGHT) {
            handle_right_click(event.button.x, event.button.y);
        } else if (auto cmd = parser.to_command(event)) {
            // El Ok (ENTER) solo sirve con el día terminado: lo atiende
            // handle_day_end_event.
            if (!std::holds_alternative<ConfirmNextDayCommand>(*cmd)) {
                conexion.send(*cmd);
            }
        }
    }
}

void GameLoop::handle_chat_event(const SDL_Event& event) {
    if (event.type == SDL_TEXTINPUT) {
        chat.type(event.text.text);
    } else if (parser.is_chat_erase(event)) {
        chat.erase();
    } else if (parser.is_chat_history_previous(event)) {
        chat.previous();
    } else if (parser.is_chat_history_next(event)) {
        chat.next();
    } else if (parser.is_chat_key(event)) {
        if (auto texto = chat.submit()) {
            conexion.send(ChatCommand{*texto});
        }
        SDL_StopTextInput();
    }
}

void GameLoop::open_chat() {
    chat.open();
    // Las teclas soltadas mientras se escribe van al chat: se olvidan las
    // direcciones apretadas, si no el personaje seguiría caminando solo.
    caminata.clear();
    SDL_StartTextInput();
}

void GameLoop::close_chat() {
    chat.close();
    SDL_StopTextInput();
}

void GameLoop::handle_click(int x, int y) {
    if (auto slot = imagen.slot_at(x, y)) {
        partida.select_slot(*slot);
        return;
    }
    const Uint32 ahora = SDL_GetTicks();
    if (ahora < accion_hasta || partida.am_i_unconscious()) {
        return;  // Todavía está terminando la acción anterior (o no se puede mover).
    }
    // Click en el mapa: usar el objeto elegido sobre esa baldosa. Si está lejos
    // o el objeto no sirve ahí, el server lo ignora.
    const size_t slot_elegido = partida.get_selected_slot();
    const Position objetivo = imagen.tile_at(x, y);
    // Click sobre otro jugador: regalarle lo elegido (todo el casillero). Si no
    // se puede regalar (una herramienta, la cama), el server avisa por qué.
    const InventorySlot& elegido = partida.get_inventory().at(slot_elegido);
    if (const auto otro = partida.other_player_at(objetivo)) {
        if (elegido.item != ItemType::NONE) {
            conexion.send(
                    OfferGiftCommand{static_cast<uint8_t>(slot_elegido), *otro, elegido.quantity});
        }
        return;
    }
    conexion.send(UseItemCommand{static_cast<uint8_t>(slot_elegido), objetivo});

    // Con una herramienta, el personaje hace la acción (solo se ve: lo que pasa
    // en el mundo lo decide el server).
    if (auto animacion = tool_animation(partida.get_inventory().at(slot_elegido).item)) {
        imagen.play_action(partida.get_my_id(), *animacion, objetivo);
        accion_hasta = ahora + static_cast<Uint32>(character_action_duration_ms(*animacion));
        if (auto sonido = tool_sound(*animacion)) {
            audio.play_effect(*sonido);
        }
    }
}

void GameLoop::handle_right_click(int x, int y) {
    if (imagen.slot_at(x, y)) {
        return;  // Sobre la barra de inventario no hay baldosa con la que interactuar.
    }
    // Interactuar con la baldosa sin usar un objeto (cosechar, ordeñar, juntar
    // huevos, abrir un cofre, hablar con un comerciante). Qué pasa lo decide el
    // server según lo que haya ahí; si está lejos o no hay nada, lo ignora.
    conexion.send(InteractCommand{imagen.tile_at(x, y)});
}

void GameLoop::handle_chest_click(int x, int y) {
    if (cofre.is_close_button(x, y)) {
        close_chest();
        return;
    }
    const ChestContents& contenido = *partida.get_open_chest();
    // Se pasa el casillero entero; el server decide si entra.
    if (const auto del_cofre = cofre.slot_at(x, y)) {
        const InventorySlot& slot = contenido[*del_cofre];
        if (slot.item != ItemType::NONE) {
            conexion.send(ChestMoveCommand{false, static_cast<uint8_t>(*del_cofre), slot.quantity});
        }
    } else if (const auto de_la_barra = imagen.slot_at(x, y)) {
        const InventorySlot& slot = partida.get_inventory().at(*de_la_barra);
        if (slot.item != ItemType::NONE) {
            conexion.send(
                    ChestMoveCommand{true, static_cast<uint8_t>(*de_la_barra), slot.quantity});
        }
    }
    // Un click en otro lado no hace nada mientras el cofre está abierto.
}

void GameLoop::handle_game_completed_event(const SDL_Event& event) {
    // Mientras está el cartel no se camina: se olvidan las teclas apretadas.
    caminata.clear();
    const bool click_boton = event.type == SDL_MOUSEBUTTONDOWN &&
                             event.button.button == SDL_BUTTON_LEFT &&
                             felicitacion.is_continue_button(event.button.x, event.button.y);
    if (click_boton || parser.is_chat_key(event) || parser.is_settings_toggle(event)) {
        partida.dismiss_game_completed();  // La partida sigue.
    }
}

void GameLoop::close_chest() {
    conexion.send(CloseChestCommand{});
    partida.close_chest();
}

void GameLoop::handle_gift_click(int x, int y) {
    if (regalo.is_accept_button(x, y) || regalo.is_reject_button(x, y)) {
        conexion.send(AnswerGiftCommand{regalo.is_accept_button(x, y)});
        partida.answer_gift();  // El resultado llega por el chat.
    }
}

void GameLoop::handle_day_end_event(const SDL_Event& event) {
    // Las teclas soltadas no llegan a la caminata mientras dura el cartel: se
    // olvidan, así el personaje no sigue caminando solo al día siguiente.
    caminata.clear();
    const bool click_ok = event.type == SDL_MOUSEBUTTONDOWN &&
                          event.button.button == SDL_BUTTON_LEFT &&
                          fin_dia.is_ok_button(event.button.x, event.button.y);
    const auto cmd = parser.to_command(event);
    const bool enter = cmd && std::holds_alternative<ConfirmNextDayCommand>(*cmd);
    if (click_ok || enter) {
        confirm_day_end();
    }
}

void GameLoop::confirm_day_end() {
    if (partida.confirm_ok()) {
        conexion.send(ConfirmNextDayCommand{});
    }
}

void GameLoop::send_movement() {
    if (partida.is_waiting_ok() || partida.am_i_unconscious()) {
        return;  // El server no lo mueve: hasta el día siguiente no camina.
    }
    if (SDL_GetTicks() < accion_hasta) {
        return;  // Mientras usa una herramienta no camina (como en el juego original).
    }
    // Agotado camina a la mitad de velocidad: el server no acepta pasos más seguidos.
    const uint32_t paso_ms = step_duration_ms(partida.get_condition(partida.get_my_id()));
    if (auto direccion = caminata.update(SDL_GetTicks(), paso_ms)) {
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

void GameLoop::handle_controls_event(const SDL_Event& event) {
    if (parser.is_settings_toggle(event) || parser.is_controls_toggle(event)) {
        controles.close();
    } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
        controles.mouse_down(event.button.x, event.button.y);
    }
}

void GameLoop::open_controls() {
    controles.open();
    mapa_general.close();
    // Mientras está abierta, las teclas no llegan a la caminata: se olvidan.
    caminata.clear();
}

void GameLoop::do_panel_action(PanelAction accion) {
    switch (accion) {
        case PanelAction::VOLUME_CHANGED:
            audio.apply_volumes();
            break;
        case PanelAction::SHOW_CONTROLS:
            open_controls();
            break;
        case PanelAction::COPY_CODE:
            SDL_SetClipboardText(panel.get_code().c_str());
            conexion.send(EnableMultiplayerCommand{});
            break;
        case PanelAction::QUIT:
            running = false;  // Cierre prolijo: se corta la conexión y se joinean los hilos.
            break;
        case PanelAction::NONE:
            break;
    }
}

void GameLoop::process_server_events() {
    // Un mismo efecto suena una sola vez por frame aunque lleguen varios
    // eventos juntos (por ejemplo, dos jugadores arando a la vez).
    std::set<SoundEffect> sonidos;
    // Para el sonido de compra/venta: no hay un evento único que diga "se
    // cerró un trato", así que se arma con dos eventos que llegan juntos
    // (ver transaction_done en el server): le habló un comerciante y le
    // cambió el oro.
    const uint32_t oro_antes = partida.get_status().gold;
    bool le_hablo_un_comerciante = false;
    while (auto msg = conexion.try_pop_event()) {
        if (auto sonido = sound_for(partida, *msg)) {
            sonidos.insert(*sonido);
        }
        if (const auto* accion = std::get_if<PlayerActionEvent>(&*msg)) {
            animate_other_player(*accion);
        }
        if (const auto* texto = std::get_if<ChatMessageEvent>(&*msg)) {
            le_hablo_un_comerciante |= texto->kind == ChatKind::MERCHANT;
        }
        // Antes de aplicarlos: se compara con lo que había (qué ganó mi
        // inventario, qué animal dejó de tener producto).
        if (const auto* inventario = std::get_if<InventoryUpdatedEvent>(&*msg)) {
            recolecciones.on_inventory(partida.get_inventory(), inventario->inventory_slots,
                                       SDL_GetTicks());
        } else if (const auto* animales = std::get_if<AnimalsEvent>(&*msg)) {
            recolecciones.on_animals(partida.get_animals(), animales->animals, SDL_GetTicks());
        }
        partida.update(*msg);
    }
    if (le_hablo_un_comerciante && partida.get_status().gold != oro_antes) {
        sonidos.insert(SoundEffect::TRADE);
    }
    for (const SoundEffect sonido: sonidos) {
        audio.play_effect(sonido);
    }
    chat.sync(partida.get_chat().size(), SDL_GetTicks());
}

void GameLoop::animate_other_player(const PlayerActionEvent& accion) {
    if (!partida.should_animate(accion)) {
        return;
    }
    // La misma animación que hace mi jugador con esa herramienta.
    if (const auto animacion = tool_animation(accion.item)) {
        imagen.play_action(accion.id, *animacion, accion.target);
    }
}

void GameLoop::update_music() {
    if (const auto zona = partida.get_my_zone()) {
        audio.play_music(music_for_zone(*zona));
    }
    audio.update();
}
