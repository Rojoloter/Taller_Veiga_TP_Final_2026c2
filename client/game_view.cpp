#include "game_view.h"

#include <algorithm>
#include <utility>
#include <vector>

GameView::GameView(const std::string& title):
        sdl(SDL_INIT_VIDEO),
        window(title, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, ANCHO, ALTO,
               SDL_WINDOW_RESIZABLE),
        renderer(window, -1, SDL_RENDERER_ACCELERATED),
        pintor(renderer),
        camara(ANCHO, ALTO, TAM_JUGADOR),
        mapa(renderer),
        vista_panel(renderer) {
    renderer.SetLogicalSize(ANCHO, ALTO);
}

void GameView::forget_missing_players(const GameState& partida) {
    for (auto it = poses.begin(); it != poses.end();) {
        if (partida.get_players().count(it->first) == 0) {
            it = poses.erase(it);
        } else {
            ++it;
        }
    }
}

const GameView::Pose& GameView::update_pose(PlayerId id, const Position& pos, Uint32 ahora) {
    const auto [it, nuevo] = poses.try_emplace(id, Pose{pos, 0, false});
    Pose& pose = it->second;
    if (!nuevo && (pose.ultima_pos.x != pos.x || pose.ultima_pos.y != pos.y)) {
        pose.corre_hasta = ahora + CORRER_MS;
        if (pos.x != pose.ultima_pos.x) {
            pose.espejado = pos.x < pose.ultima_pos.x;
        }
        pose.ultima_pos = pos;
    }
    return pose;
}
void GameView::draw_player(const GameState& partida, PlayerId id, const Position& pos,
                           Uint32 ahora) {
    const Pose& pose = update_pose(id, pos, ahora);
    const bool corriendo = ahora < pose.corre_hasta;
    const CharacterAnimation animacion =
            corriendo ? CharacterAnimation::RUN : CharacterAnimation::IDLE;
    const Uint32 duracion_frame = corriendo ? FRAME_CORRER_MS : FRAME_REPOSO_MS;

    // Los pies apoyan en el centro del borde inferior de la baldosa.
    const ScreenPoint esquina = camara.to_screen(pos.x, pos.y);
    const SDL2pp::Point pies(esquina.x + TAM_JUGADOR / 2, esquina.y + TAM_JUGADOR);
    pintor.draw(partida.get_hairstyle(id), animacion, static_cast<int>(ahora / duracion_frame),
                pies, pose.espejado, ESCALA_PERSONAJE);

    if (id == partida.get_my_id()) {
        SDL2pp::Rect baldosa(esquina.x, esquina.y, TAM_JUGADOR, TAM_JUGADOR);
        renderer.SetDrawColor(255, 255, 255, 255);
        renderer.DrawRect(baldosa);
    }
}
void GameView::render(const GameState& partida, const SettingsPanel& panel) {
    renderer.SetDrawColor(30, 34, 40, 255);
    renderer.Clear();

    // La cámara sigue a mi jugador; el mapa se dibuja antes que los personajes.
    const Zone& zona = partida.get_zone();
    const auto yo = partida.get_players().find(partida.get_my_id());
    if (yo != partida.get_players().end()) {
        camara.follow(yo->second, zona.get_width(), zona.get_height());
    }
    mapa.render(zona, camara);

    forget_missing_players(partida);
    std::vector<std::pair<PlayerId, Position>> jugadores(partida.get_players().begin(),
                                                         partida.get_players().end());
    std::sort(jugadores.begin(), jugadores.end(), [](const auto& a, const auto& b) {
        return a.second.y < b.second.y || (a.second.y == b.second.y && a.first < b.first);
    });

    const Uint32 ahora = SDL_GetTicks();
    for (const auto& [id, pos]: jugadores) {
        draw_player(partida, id, pos, ahora);
    }
    vista_panel.draw(panel, ANCHO, ALTO);
    renderer.Present();
}

void GameView::show_message(const std::string& title, const std::string& text) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title.c_str(), text.c_str(), window.Get());
}
