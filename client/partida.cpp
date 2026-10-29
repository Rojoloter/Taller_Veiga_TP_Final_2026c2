#include "partida.h"

#include <variant>

Partida::Partida(PlayerId mi_id): mi_id_(mi_id) {}

void Partida::actualizar(const ServerMessage& msg) {
    std::visit([this](const auto& evento) { aplicar(evento); }, msg);
}

void Partida::aplicar(const PlayerJoinedEvent& e) { jugadores[e.id] = e.pos; }
void Partida::aplicar(const PlayerMovedEvent& e) { jugadores[e.id] = e.pos; }
void Partida::aplicar(const PlayerLeftEvent& e) { jugadores.erase(e.id); }
