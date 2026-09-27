#include "game.h"

#include "server_error.h"

Game::Game(const std::string& name, const uint8_t required_players):
        name(name), max_players(required_players), current_players(1) {}

bool Game::is_complete() const { return current_players == max_players; }

void Game::add_player() {
    if (is_complete()) {
        throw GameFullError();
    }
    current_players++;
}

const std::string& Game::get_name() const { return name; }

uint8_t Game::get_current_players() const { return current_players; }

uint8_t Game::get_max_players() const { return max_players; }
