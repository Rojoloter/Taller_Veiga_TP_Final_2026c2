#include "game.h"

#include <utility>

Game::Game(const std::string& game_name, uint8_t max_players):
        game_name(game_name), max_players(max_players) {}

void Game::add_player(PlayerId player_id, Position initial_position) {
    if (players.count(player_id) > 0) {
        // TODO: manejo de errores jugador ya pertenece
        return;
    }
    if (players.size() >= max_players) {
        // TODO: manejo de errores max jugadores
        return;
    }
    Player new_player = Player(player_id, initial_position);
    players.emplace(player_id, std::move(new_player));
}

void Game::remove_player(PlayerId player_id) { players.erase(player_id); }

void Game::move_player(PlayerId player_id, Direction direction) {
    auto player_it = players.find(player_id);
    if (player_it == players.end()) {
        // TODO: manejo de errores jugador no pertenece
        return;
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
