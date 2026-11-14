#include "game_state.h"

#include <variant>

namespace {

// TODO: provisorio hasta que el server mande el mapa (un mensaje ZONE al
// entrar a la partida y al cambiar de zona). 20 es el tamaño de la granja que
// hoy usa el server (HARDCODED_FARM_DIMENSIONS en server/match.cpp).
constexpr uint16_t TAM_ZONA_PROVISORIA = 20;

}  // namespace

GameState::GameState(PlayerId mi_id):
        mi_id_(mi_id), zona(ZoneKind::FARM, TAM_ZONA_PROVISORIA, TAM_ZONA_PROVISORIA) {}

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
void GameState::apply(const TimeUpdatedEvent& e) {
    dia_ = e.day;
    minuto_del_dia_ = e.minute_of_day;
}
void GameState::apply(const InventoryUpdatedEvent& e) { inventario_ = e.inventory_slots; }
void GameState::apply(const DayEndedEvent& e) {
    dia_ = static_cast<uint16_t>(e.dia);
    esperando_ok_ = true;
}
void GameState::apply(const NewDayEvent& e) {
    dia_ = static_cast<uint16_t>(e.dia);
    minuto_del_dia_ = 0;
    esperando_ok_ = false;
}
void GameState::select_slot(size_t slot) {
    if (slot < inventario_.size()) {
        slot_seleccionado_ = slot;
    }
}

void GameState::apply(const ZoneEvent& e) { zona = e.zone; }

Hairstyle GameState::get_hairstyle(PlayerId id) const {
    const auto it = peinados.find(id);
    return it == peinados.end() ? Hairstyle::BALD : it->second;
}
