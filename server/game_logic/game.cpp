#include "game.h"

#include <utility>

#include "../server_error.h"

Game::Game(const std::string& game_name, uint8_t max_players, int farm_width, int farm_height):
        game_name(game_name),
        max_players(max_players),
        farm_width(farm_width),
        farm_height(farm_height),
        farm(farm_width, farm_height),
        generator(std::random_device{}()),
        day_cycle(MS_POR_MINUTO_DEFAULT) {}

void Game::add_player(PlayerId player_id, Position initial_position) {
    if (players.count(player_id) > 0) {
        throw ClientAlreadyInGameError();
    }
    if (players.size() >= max_players) {
        throw GameFullError();
    }
    Player new_player = Player(player_id, initial_position);
    players.emplace(player_id, std::move(new_player));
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


void Game::move_player(PlayerId player_id, Direction direction) {
    auto player_it = players.find(player_id);
    if (player_it == players.end()) {
        throw ClientNotInGameError();
    }
    if (day_cycle.is_waiting_ok() || player_it->second.is_unconscious()) {
        return;
    }
    Position pos = player_it->second.get_position();
    switch (direction) {
        case Direction::UP:
            pos.y--;
            break;
        case Direction::DOWN:
            pos.y++;
            break;
        case Direction::LEFT:
            pos.x--;
            break;
        case Direction::RIGHT:
            pos.x++;
            break;
    }
    if (pos.x < 0 || pos.y < 0 || pos.x >= farm_width || pos.y >= farm_height) {
        return;
    }
    player_it->second.move(direction);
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
