#ifndef PARTIDA_H
#define PARTIDA_H
 
#include <cstdint>
#include <map>
#include <optional>
 
#include "../common/message.h"
 
class Partida {
    std::map<PlayerId, Position> jugadores;
    std::optional<PlayerId> mi_id_;  
    void Partida::aplicar(const YourIdEvent& e);
    void Partida::aplicar(const PlayerJoinedEvent& e);
    void Partida::aplicar(const PlayerMovedEvent& e);
    void Partida::aplicar(const PlayerLeftEvent& e);
public:
    void actualizar(const ServerMessage& msg);
 
    const std::map<PlayerId, Position>& todos_jugadores() const { return jugadores; }
    std::optional<PlayerId> mi_id() const { return mi_id_; }
};
 
#endif
