#include "game.h"

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

#include "../server_error.h"

Game::Game(const std::string& game_name, uint8_t max_players, Map game_map):
        game_name(game_name),
        max_players(max_players),
        map(std::move(game_map)),
        farm(map.farm.get_width(), map.farm.get_height()),
        generator(std::random_device{}()),
        day_cycle(MS_POR_MINUTO_DEFAULT) {}

Position Game::spawn_position() const {
    const Zone& zone = map.farm;
    const std::vector<MapObject>& objects = zone.get_objects();
    const auto cabin = std::find_if(objects.begin(), objects.end(),
                                    [](const MapObject& o) { return o.type == ObjectType::CABIN; });
    if (cabin != objects.end()) {
        const ObjectSize size = object_size(ObjectType::CABIN);
        const Position door{static_cast<int16_t>(cabin->x + size.width / 2),
                            static_cast<int16_t>(cabin->y + size.height)};
        if (zone.can_walk(door.x, door.y)) {
            return door;
        }
    }
    // La puerta da al borde o a algo que no se camina: la primera baldosa libre.
    for (int16_t y = 0; y < zone.get_height(); ++y) {
        for (int16_t x = 0; x < zone.get_width(); ++x) {
            if (zone.can_walk(x, y)) {
                return {x, y};
            }
        }
    }
    throw InvalidPositionError();
}

Position Game::add_player(PlayerId player_id) {
    if (players.count(player_id) > 0) {
        throw ClientAlreadyInGameError();
    }
    if (players.size() >= max_players) {
        throw GameFullError();
    }
    const Position spawn = spawn_position();
    players.emplace(player_id, Player(player_id, spawn, ZoneId{ZoneKind::FARM}));
    return spawn;
}

std::vector<ServerMessage> Game::remove_player(PlayerId player_id) {
    players.erase(player_id);
    if (day_cycle.on_player_left(player_id)) {
        return start_day();
    }
    return {};
}

std::vector<ServerMessage> Game::tick(int64_t dt_ms) {
    const DayTick tick_dia = day_cycle.tick(dt_ms, players);
    std::vector<ServerMessage> eventos;
    if (tick_dia.minutos > 0) {
        eventos.push_back(get_time());
    }
    if (tick_dia.fin_de_dia) {
        eventos.push_back(*tick_dia.fin_de_dia);
    }
    return eventos;
}

std::vector<ServerMessage> Game::confirm_next_day(PlayerId player_id) {
    if (players.count(player_id) == 0) {
        throw ClientNotInGameError();
    }
    if (!day_cycle.confirm(player_id)) {
        return {};
    }
    return start_day();
}

std::vector<ServerMessage> Game::start_day() { return {NewDayEvent{day_cycle.get_day()}}; }

MoveResult Game::move_player(PlayerId player_id, Direction direction) {
    auto player_it = players.find(player_id);
    if (player_it == players.end()) {
        throw ClientNotInGameError();
    }
    Player& player = player_it->second;
    // Al terminar el día (esperando confirmación) o desmayado, no se mueve.
    if (day_cycle.is_waiting_ok() || player.is_unconscious()) {
        return MoveResult::BLOCKED;
    }
    const Zone& zone = get_zone(map, player.get_zone());
    const Position target = player.position_after(direction);
    if (!zone.can_walk(target.x, target.y)) {
        return MoveResult::BLOCKED;
    }
    player.move(direction);

    const std::optional<MapObject> object = zone.object_at(target.x, target.y);
    if (!object) {
        return MoveResult::MOVED;
    }
    const std::optional<ExitDestination> exit = exit_destination(object->type, player.get_zone());
    if (!exit) {
        return MoveResult::MOVED;
    }
    // El mapa está validado: la salida de destino siempre existe.
    const std::optional<MapObject> arrival = get_zone(map, exit->zone).find_object(exit->arrival);
    if (!arrival) {
        return MoveResult::MOVED;
    }
    player.teleport(exit->zone, Position{arrival->x, arrival->y});
    return MoveResult::CHANGED_ZONE;
}

const Zone& Game::get_player_zone(PlayerId player_id) const {
    auto it = players.find(player_id);
    if (it == players.end()) {
        throw ClientNotInGameError();
    }
    return get_zone(map, it->second.get_zone());
}

ZoneId Game::get_player_zone_id(PlayerId player_id) const {
    auto it = players.find(player_id);
    if (it == players.end()) {
        throw ClientNotInGameError();
    }
    return it->second.get_zone();
}
TimeUpdatedEvent Game::get_time() const {
    return TimeUpdatedEvent{static_cast<uint16_t>(day_cycle.get_day()),
                            static_cast<uint16_t>(day_cycle.get_minute_of_day())};
}

const Inventory& Game::get_inventory(PlayerId player_id) const {
    const auto player_it = players.find(player_id);
    if (player_it == players.end()) {
        throw ClientNotInGameError();
    }
    return player_it->second.get_inventory();
}
std::map<PlayerId, Position> Game::get_players_positions() const {
    std::map<PlayerId, Position> positions;
    for (const auto& pair: players) {
        positions.emplace(pair.first, pair.second.get_position());
    }
    return positions;
}

bool Game::can_act(PlayerId player_id) const {
    const auto it = players.find(player_id);
    if (it == players.end()) {
        throw ClientNotInGameError();
    }
    return !day_cycle.is_waiting_ok() && !it->second.is_unconscious();
}

Position Game::get_player_position(PlayerId player_id) const {
    const auto it = players.find(player_id);
    if (it == players.end()) {
        throw ClientNotInGameError();
    }
    return it->second.get_position();
}
