#include "player.h"

#include "../server_error.h"

Player::Player(PlayerId player_id, Position initial_position):
        player_id(player_id), player_position(initial_position) {
    inventory[0] = {ItemType::PICKAXE, 1};
    inventory[1] = {ItemType::WATERING_CAN, 1};
    inventory[2] = {ItemType::SHOVEL, 1};
    inventory[3] = {ItemType::SWORD, 1};
}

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
            throw InvalidMovementError();
        }
    }
}
