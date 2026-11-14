#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <map>
#include <cstddef>
#include <cstdint>

#include "../common/map.h"
#include "../common/message.h"

#include "character.h"
// Lo que el cliente sabe de la partida, armado solo con los eventos del server.
class GameState {
    PlayerId mi_id_;
    std::map<PlayerId, Position> jugadores;
    std::map<PlayerId, Hairstyle> peinados;
    // Zona del mapa donde está el jugador.
    Zone zona;
    uint16_t dia_ = 1;
    uint16_t minuto_del_dia_ = 0;
    Inventory inventario_{};
    size_t slot_seleccionado_ = 0;
    bool esperando_ok_ = false;

    void apply(const PlayerJoinedEvent& e);
    void apply(const PlayerMovedEvent& e);
    void apply(const PlayerLeftEvent& e);
    void apply(const TimeUpdatedEvent& e);
    void apply(const InventoryUpdatedEvent& e);
    void apply(const DayEndedEvent& e);
    void apply(const NewDayEvent& e);
    void apply(const ZoneEvent& e);

public:
    // `mi_id` es el id que asignó el server en el lobby (JoinedEvent).
    explicit GameState(PlayerId mi_id);

    void update(const ServerMessage& msg);

    const std::map<PlayerId, Position>& get_players() const { return jugadores; }
    PlayerId get_my_id() const { return mi_id_; }
    Hairstyle get_hairstyle(PlayerId id) const;
    const Zone& get_zone() const { return zona; }
     uint16_t get_day() const { return dia_; }
    uint16_t get_minute_of_day() const { return minuto_del_dia_; }
    const Inventory& get_inventory() const { return inventario_; }
    size_t get_selected_slot() const { return slot_seleccionado_; }
    // Elige el slot del inventario (se ignora si no existe).
    void select_slot(size_t slot);
    // True si terminó el día y el server espera mi confirmación.
    bool is_waiting_ok() const { return esperando_ok_; }

};

#endif
