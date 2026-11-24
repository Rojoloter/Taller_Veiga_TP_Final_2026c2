#include "game_state.h"

#include <algorithm>
#include <variant>

// Arranca con una zona vacía: no se dibuja mapa hasta que llega la real (el
// server la manda apenas se entra a la partida, con un mensaje ZONE).
GameState::GameState(PlayerId mi_id): mi_id_(mi_id), zona(ZoneKind::FARM, 0, 0) {}

void GameState::update(const ServerMessage& msg) {
    std::visit([this](const auto& evento) { apply(evento); }, msg);
}

void GameState::apply(const PlayerJoinedEvent& e) {
    jugadores[e.id] = e.pos;
    zonas_jugadores[e.id] = e.zone;
    peinados[e.id] = hairstyle_from_id(e.hairstyle);
    condiciones[e.id] = e.condition;
}
void GameState::apply(const PlayerMovedEvent& e) {
    jugadores[e.id] = e.pos;
    zonas_jugadores[e.id] = e.zone;
}
void GameState::apply(const PlayerLeftEvent& e) {
    jugadores.erase(e.id);
    zonas_jugadores.erase(e.id);
    peinados.erase(e.id);
    condiciones.erase(e.id);
}

std::optional<ZoneId> GameState::get_my_zone() const {
    const auto mia = zonas_jugadores.find(mi_id_);
    if (mia == zonas_jugadores.end()) {
        return std::nullopt;
    }
    return mia->second;
}

bool GameState::is_in_my_zone(PlayerId id) const {
    const auto mia = zonas_jugadores.find(mi_id_);
    const auto suya = zonas_jugadores.find(id);
    return mia != zonas_jugadores.end() && suya != zonas_jugadores.end() &&
           mia->second == suya->second;
}
void GameState::apply(const TimeUpdatedEvent& e) {
    dia_ = e.day;
    minuto_del_dia_ = e.minute_of_day;
}
void GameState::apply(const InventoryUpdatedEvent& e) { inventario_ = e.inventory_slots; }
void GameState::apply(const DayEndedEvent& e) {
    dia_ = static_cast<uint16_t>(e.dia);
    esperando_ok_ = true;
    motivo_fin_dia_ = e.reason;
    ok_confirmado_ = false;
}
void GameState::apply(const NewDayEvent& e) {
    dia_ = static_cast<uint16_t>(e.dia);
    minuto_del_dia_ = 0;
    esperando_ok_ = false;
    ok_confirmado_ = false;
}
bool GameState::confirm_ok() {
    if (!esperando_ok_ || ok_confirmado_) {
        return false;
    }
    ok_confirmado_ = true;
    return true;
}
void GameState::select_slot(size_t slot) {
    if (slot < inventario_.size()) {
        slot_seleccionado_ = slot;
    }
}

void GameState::apply(const ZoneEvent& e) { zona = e.zone; }

void GameState::apply(const WorldMapEvent& e) { mapa_general = e; }

void GameState::apply(const AnimalsEvent& e) { animales = e.animals; }

void GameState::apply(const FurnitureEvent& e) { muebles = e.furniture; }

std::optional<ZoneId> GameState::get_player_zone(PlayerId id) const {
    const auto it = zonas_jugadores.find(id);
    if (it == zonas_jugadores.end()) {
        return std::nullopt;
    }
    return it->second;
}

void GameState::apply(const SoilUpdatedEvent& e) { soil_tiles[{e.pos.x, e.pos.y}] = e; }

void GameState::apply(const ChatMessageEvent& e) { chat.push_back(e); }

void GameState::apply(const PlayerStatusEvent& e) { estado_jugador = e; }

Hairstyle GameState::get_hairstyle(PlayerId id) const {
    const auto it = peinados.find(id);
    return it == peinados.end() ? Hairstyle::BALD : it->second;
}

void GameState::apply(const GiftOfferedEvent& e) { regalo_pendiente = e; }

void GameState::apply(const GiftClosedEvent&) { regalo_pendiente.reset(); }

std::optional<PlayerId> GameState::other_player_at(Position baldosa) const {
    const auto otro = std::find_if(jugadores.begin(), jugadores.end(), [&](const auto& par) {
        return par.first != mi_id_ && is_in_my_zone(par.first) && par.second.x == baldosa.x &&
               par.second.y == baldosa.y;
    });
    if (otro == jugadores.end()) {
        return std::nullopt;
    }
    return otro->first;
}

void GameState::apply(const PlayerConditionEvent& e) { condiciones[e.id] = e.condition; }

bool GameState::is_unconscious(PlayerId id) const {
    return get_condition(id) == PlayerCondition::UNCONSCIOUS;
}

PlayerCondition GameState::get_condition(PlayerId id) const {
    const auto condicion = condiciones.find(id);
    return condicion == condiciones.end() ? PlayerCondition::AWAKE : condicion->second;
}

void GameState::apply(const RocksEvent& e) { rocas[e.level] = e.rocks; }

std::vector<RockInfo> GameState::get_rocks_here() const {
    const std::optional<ZoneId> aca = get_my_zone();
    if (!aca || aca->kind != ZoneKind::CAVE) {
        return {};
    }
    const auto nivel = rocas.find(aca->level);
    return nivel == rocas.end() ? std::vector<RockInfo>{} : nivel->second;
}

void GameState::apply(const EnemiesEvent& e) { enemigos[e.level] = e.enemies; }

std::vector<EnemyInfo> GameState::get_enemies_here() const {
    const std::optional<ZoneId> aca = get_my_zone();
    if (!aca || aca->kind != ZoneKind::CAVE) {
        return {};
    }
    const auto nivel = enemigos.find(aca->level);
    return nivel == enemigos.end() ? std::vector<EnemyInfo>{} : nivel->second;
}

void GameState::apply(const ChestContentsEvent& e) { cofre_abierto = e.contents; }

void GameState::apply(const ChestClosedEvent&) { cofre_abierto.reset(); }

void GameState::apply(const LootEvent& e) { botines[e.level] = e.drops; }

std::vector<Position> GameState::get_loot_here() const {
    const std::optional<ZoneId> aca = get_my_zone();
    if (!aca || aca->kind != ZoneKind::CAVE) {
        return {};
    }
    const auto nivel = botines.find(aca->level);
    return nivel == botines.end() ? std::vector<Position>{} : nivel->second;
}

void GameState::apply(const FlamesEvent& e) { llamas[e.level] = e.flames; }

std::vector<FlameInfo> GameState::get_flames_here() const {
    const std::optional<ZoneId> aca = get_my_zone();
    if (!aca || aca->kind != ZoneKind::CAVE) {
        return {};
    }
    const auto nivel = llamas.find(aca->level);
    return nivel == llamas.end() ? std::vector<FlameInfo>{} : nivel->second;
}

void GameState::apply(const MineChestsEvent& e) { cofres_mina[e.level] = e.chests; }

std::vector<MineChestInfo> GameState::get_mine_chests_here() const {
    const std::optional<ZoneId> aca = get_my_zone();
    if (!aca || aca->kind != ZoneKind::CAVE) {
        return {};
    }
    const auto nivel = cofres_mina.find(aca->level);
    return nivel == cofres_mina.end() ? std::vector<MineChestInfo>{} : nivel->second;
}

void GameState::apply(const BloodEvent& e) { sangre[e.level] = e.stains; }

std::vector<Position> GameState::get_blood_here() const {
    const std::optional<ZoneId> aca = get_my_zone();
    if (!aca || aca->kind != ZoneKind::CAVE) {
        return {};
    }
    const auto nivel = sangre.find(aca->level);
    return nivel == sangre.end() ? std::vector<Position>{} : nivel->second;
}

void GameState::apply(const GameCompletedEvent&) { felicitacion_pendiente = true; }
