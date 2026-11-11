#include "game.h"

#include <utility>

#include "../server_error.h"

Game::Game(const std::string& game_name, const uint8_t max_players, const int farm_width, const int farm_height):
game_name(game_name), max_players(max_players),
farm(farm_width, farm_height), generator(std::random_device{}()) {}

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

void Game::remove_player(PlayerId player_id) { players.erase(player_id); }

void Game::move_player(PlayerId player_id, Direction direction) {
    auto player_it = players.find(player_id);
    if (player_it == players.end()) {
        throw ClientNotInGameError();
    }
    player_it->second.move(direction);
}

std::map<PlayerId, Position> Game::get_players_positions() const {
    std::map<PlayerId, Position> positions;
    for (const auto& pair: players) {
        positions.emplace(pair.first, pair.second.get_position());
    }
    return positions;
}
