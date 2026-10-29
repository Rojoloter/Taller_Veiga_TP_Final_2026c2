#include "game_view.h"

GameView::GameView(const std::string& title):
        sdl(SDL_INIT_VIDEO),
        window(title, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, ANCHO, ALTO,
               SDL_WINDOW_RESIZABLE),
        renderer(window, -1, SDL_RENDERER_ACCELERATED) {
    renderer.SetLogicalSize(ANCHO, ALTO);
}

void GameView::render(const GameState& partida) {
    renderer.SetDrawColor(30, 34, 40, 255);
    renderer.Clear();

    for (const auto& [id, pos]: partida.get_players()) {
        SDL2pp::Rect rect(pos.x * TAM_JUGADOR, pos.y * TAM_JUGADOR, TAM_JUGADOR, TAM_JUGADOR);
        renderer.SetDrawColor(70, 140, 220, 255);
        renderer.FillRect(rect);
        if (id == partida.get_my_id()) {
            renderer.SetDrawColor(255, 255, 255, 255);
            renderer.DrawRect(rect);
        }
    }
    renderer.Present();
}

void GameView::show_message(const std::string& title, const std::string& text) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title.c_str(), text.c_str(), window.Get());
}
