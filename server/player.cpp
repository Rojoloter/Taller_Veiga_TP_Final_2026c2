#include "player.h"

#include <utility>

Player::Player(PlayerId player_id, Position initial_position):
        player_id(player_id), player_position(initial_position) {}

Position Player::get_position() const { return player_position; }

void Player::move(Direction direction) {
    switch (direction) {
        case Direction::UP: {
            player_position.y--;
            break;
        }
        case Direction::DOWN: {
            player_position.y++;
            break;
        }
        case Direction::LEFT: {
            player_position.x--;
            break;
        }
        case Direction::RIGHT: {
            player_position.x++;
            break;
        }
        default: {
            // TODO: Manejo de errores movimiento invalido
        }
    }
}
