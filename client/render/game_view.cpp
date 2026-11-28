#include "game_view.h"

#include "../../common/game/furniture_rules.h"
#include "../../common/map/map.h"

#include "window_size.h"

namespace {

// El lado de la ventana según el espacio libre de la pantalla principal (sin
// la barra de tareas). Si no se puede saber, el tamaño del juego.
int window_side() {
    SDL_Rect libre;
    if (SDL_GetDisplayUsableBounds(0, &libre) != 0) {
        return GameView::ANCHO;
    }
    return window_size::initial_side(libre.w, libre.h, GameView::ANCHO);
}

}  // namespace

GameView::GameView(const std::string& title):
        video(SDL_INIT_VIDEO),
        // El video ya está prendido (`video` se construye antes): se puede
        // preguntar el tamaño de la pantalla.
        window(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, window_side(), window_side(),
               SDL_WINDOW_RESIZABLE),
        renderer(window, -1, SDL_RENDERER_ACCELERATED),
        camara(ANCHO, ALTO, TAM_BALDOSA),
        mapa(renderer),
        jugadores(renderer, TAM_BALDOSA),
        reloj(renderer),
        estado(renderer),
        vista_desmayo(renderer),
        barra(renderer, ANCHO, ALTO),
        vista_chat(renderer),
        vista_mapa(renderer),
        vista_fin_dia(renderer),
        vista_regalo(renderer),
        vista_cofre(renderer),
        vista_felicitacion(renderer),
        vista_panel(renderer),
        vista_controles(renderer) {
    renderer.SetLogicalSize(ANCHO, ALTO);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
}

void GameView::render(const GameState& partida, const SettingsPanel& panel,
                      const DayEndPanel& fin_dia, const GiftPanel& regalo, const ChestPanel& cofre,
                      const GameCompletedPanel& felicitacion, const ChatBox& chat,
                      const WorldMap& mapa_general, const ControlsPanel& controles,
                      const std::vector<CollectPopup>& recolecciones) {
    renderer.SetDrawColor(30, 34, 40, 255);
    renderer.Clear();

    const Uint32 ahora = SDL_GetTicks();
    jugadores.update(partida, ahora);

    // La cámara sigue a mi jugador (también a mitad de un paso).
    const Zone& zona = partida.get_zone();
    if (const auto yo = jugadores.my_pixel(partida, ahora)) {
        camara.follow_point(yo->x, yo->y, zona.get_width(), zona.get_height());
    }

    // El mundo: mapa, baldosa apuntada y jugadores.
    mapa.render(zona, partida.get_soil(), partida.get_animals(), partida.get_furniture(),
                partida.get_rocks_here(), partida.get_mine_chests_here(), partida.get_blood_here(),
                partida.get_enemies_here(), partida.get_loot_here(), partida.get_flames_here(),
                camara);
    if (!panel.is_open() && !partida.is_waiting_ok() && !mapa_general.is_open() &&
        !controles.is_open() && !partida.am_i_unconscious() && !partida.get_open_chest()) {
        draw_hovered_tile(partida);
    }
    jugadores.draw(partida, camara, ahora);
    mapa.draw_collect_popups(zona, recolecciones, camara, ahora);

    // El HUD, encima del mundo.
    reloj.draw(partida, ANCHO, ALTO);
    estado.draw(partida, ANCHO);
    barra.draw(partida);
    // Desmayado: el cartel tapa el mundo y el HUD, pero no el chat ni los paneles.
    vista_desmayo.draw(partida, ANCHO, ALTO);
    vista_chat.draw(chat, partida, ahora, ALTO);

    // Los paneles, encima de todo.
    vista_mapa.draw(mapa_general, partida, ANCHO, ALTO);
    vista_regalo.draw(regalo, partida);
    const SDL_Point mouse = mouse_position();
    vista_cofre.draw(cofre, partida, mouse.x, mouse.y);
    vista_fin_dia.draw(fin_dia, partida, ANCHO, ALTO);
    vista_felicitacion.draw(felicitacion, partida, ANCHO, ALTO);
    vista_panel.draw(panel, ANCHO, ALTO);
    vista_controles.draw(controles, ANCHO, ALTO);
    renderer.Present();
}

std::optional<size_t> GameView::slot_at(int x, int y) const { return barra.slot_at(x, y); }

Position GameView::tile_at(int x, int y) const { return camara.to_tile(x, y); }

void GameView::play_action(PlayerId id, CharacterAnimation animacion, const Position& objetivo) {
    jugadores.start_action(id, animacion, objetivo, SDL_GetTicks());
}

void GameView::draw_hovered_tile(const GameState& partida) {
    const Zone& zona = partida.get_zone();
    const SDL_Point mouse = mouse_position();
    const int x = mouse.x;
    const int y = mouse.y;
    if (slot_at(x, y)) {
        return;  // El mouse está sobre la barra de inventario, no sobre el mapa.
    }
    const Position baldosa = tile_at(x, y);
    const bool en_la_zona = baldosa.x >= 0 && baldosa.y >= 0 && baldosa.x < zona.get_width() &&
                            baldosa.y < zona.get_height();
    if (!en_la_zona) {
        return;
    }
    // Con un mueble en la mano se marca todo lo que va a ocupar: la baldosa
    // apuntada es su esquina de arriba a la izquierda.
    FurnitureSize medida{1, 1};
    const Inventory& inventario = partida.get_inventory();
    const size_t slot = partida.get_selected_slot();
    if (slot < inventario.size() && is_furniture(inventario[slot].item)) {
        medida = furniture_size(inventario[slot].item);
    }
    const ScreenPoint esquina = camara.to_screen(baldosa.x, baldosa.y);
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(255, 255, 255, 140);
    renderer.DrawRect(SDL2pp::Rect(esquina.x, esquina.y, medida.width * TAM_BALDOSA,
                                   medida.height * TAM_BALDOSA));
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}

void GameView::show_message(const std::string& title, const std::string& text) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title.c_str(), text.c_str(), window.Get());
}

SDL_Point GameView::mouse_position() const {
    // SDL_GetMouseState da coordenadas de la ventana (no de los eventos): hay
    // que pasarlas a la vista lógica.
    int ventana_x = 0;
    int ventana_y = 0;
    SDL_GetMouseState(&ventana_x, &ventana_y);
    float logico_x = 0;
    float logico_y = 0;
    SDL_RenderWindowToLogical(renderer.Get(), ventana_x, ventana_y, &logico_x, &logico_y);
    return SDL_Point{static_cast<int>(logico_x), static_cast<int>(logico_y)};
}
