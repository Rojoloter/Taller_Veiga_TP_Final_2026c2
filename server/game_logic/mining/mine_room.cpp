#include "mine_room.h"

#include <utility>

#include "../../server_error.h"

MineRoom::MineRoom(const int width, const int height): width(width), height(height) {
    if (width <= 0 || height <= 0) {
        throw InvalidPositionError();
    }
    mineral_rocks.resize(height);
    for (auto& row: mineral_rocks) {
        row.resize(width);
    }
}

void MineRoom::check_valid_coordinates(const int x, const int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        throw InvalidPositionError();
    }
}

void MineRoom::place_mineral_rock(const int x, const int y, std::unique_ptr<MineralRock> rock) {
    check_valid_coordinates(x, y);
    if (mineral_rocks[y][x] == nullptr) {
        mineral_rocks[y][x] = std::move(rock);
    }
}

std::optional<MiningResult> MineRoom::mine_rock(const int x, const int y, const int duration,
                                                std::mt19937& generator) {
    check_valid_coordinates(x, y);
    if (mineral_rocks[y][x] != nullptr) {
        mineral_rocks[y][x]->mine(duration);
        if (mineral_rocks[y][x]->is_mined()) {
            const MiningResult result = mineral_rocks[y][x]->extract(generator);
            mineral_rocks[y][x].reset();
            return result;
        }
    }
    return std::nullopt;
}

bool MineRoom::has_mineral_rock(const int x, const int y) const {
    check_valid_coordinates(x, y);
    return mineral_rocks[y][x] != nullptr;
}
