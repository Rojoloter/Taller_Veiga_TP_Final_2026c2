#include "partida.h"


void Partida::actualizar(const ServerMessage& msg) {
    std::visit([this](const auto& evento) { aplicar(evento); }, msg);
}

void Partida::aplicar(const YourIdEvent& e)       { mi_id_ = e.id; }
void Partida::aplicar(const PlayerJoinedEvent& e) { jugadores[e.id] = e.pos; }
void Partida::aplicar(const PlayerMovedEvent& e)  { jugadores[e.id] = e.pos; }
void Partida::aplicar(const PlayerLeftEvent& e)   { jugadores.erase(e.id); }
