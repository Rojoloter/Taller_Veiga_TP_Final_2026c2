#include "game_state.h"

#include <variant>

GameState::GameState(PlayerId mi_id): mi_id_(mi_id) {}

void GameState::update(const ServerMessage& msg) {
    std::visit([this](const auto& evento) { apply(evento); }, msg);
}

void GameState::apply(const PlayerJoinedEvent& e) { jugadores[e.id] = e.pos; }
void GameState::apply(const PlayerMovedEvent& e) { jugadores[e.id] = e.pos; }
void GameState::apply(const PlayerLeftEvent& e) { jugadores.erase(e.id); }
