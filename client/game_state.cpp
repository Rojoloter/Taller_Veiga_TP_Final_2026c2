#include "game_state.h"

#include <variant>

GameState::GameState(PlayerId mi_id): mi_id_(mi_id) {}

void GameState::update(const ServerMessage& msg) {
    std::visit([this](const auto& evento) { apply(evento); }, msg);
}

void GameState::apply(const PlayerJoinedEvent& e) { 
    jugadores[e.id] = e.pos;
    peinados[e.id] = hairstyle_from_id(e.hairstyle); 
}
void GameState::apply(const PlayerMovedEvent& e) { jugadores[e.id] = e.pos; }
void GameState::apply(const PlayerLeftEvent& e) { 
    jugadores.erase(e.id);
    peinados.erase(e.id); 
}
Hairstyle GameState::get_hairstyle(PlayerId id) const {
    const auto it = peinados.find(id);
    return it == peinados.end() ? Hairstyle::BALD : it->second;
}