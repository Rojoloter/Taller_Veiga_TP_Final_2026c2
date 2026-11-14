#include "player.h"

#include "../server_error.h"

Player::Player(PlayerId player_id, Position initial_position, ZoneId zone):
        player_id(player_id), player_position(initial_position), zone(zone) {
    inventory[0] = {ItemType::PICKAXE, 1};
    inventory[1] = {ItemType::WATERING_CAN, 1};
    inventory[2] = {ItemType::SHOVEL, 1};
    inventory[3] = {ItemType::SWORD, 1};
}

Position Player::get_position() const { return player_position; }

ZoneId Player::get_zone() const { return zone; }

Position Player::position_after(Direction direction) const {
    Position next = player_position;
    switch (direction) {
        case Direction::UP:
            next.y--;
            break;
        case Direction::DOWN:
            next.y++;
            break;
        case Direction::LEFT:
            next.x--;
            break;
        case Direction::RIGHT:
            next.x++;
            break;
        default:
            throw InvalidMovementError();
    }
    return next;
}

void Player::move(Direction direction) { player_position = position_after(direction); }

void Player::teleport(ZoneId new_zone, Position position) {
    zone = new_zone;
    player_position = position;
}
