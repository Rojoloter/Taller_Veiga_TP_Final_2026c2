#include "mine.h"

#include <utility>

#include "../../server_error.h"

void Mine::check_valid_level(const int level) const {
    if (level < 1 || static_cast<std::size_t>(level) > rooms.size()) {
        throw MineLevelNotExistentError();
    }
}

void Mine::add_room(int width, int height) {
    if (rooms.size() >= MAX_ROOMS) {
        throw MaxLevelsError();
    }
    rooms.emplace_back(width, height);
}

void Mine::place_mineral_rock(const int level, const int x, const int y,
                              std::unique_ptr<MineralRock> rock) {
    check_valid_level(level);
    if (rock != nullptr) {
        if (rock->get_type() == MineralType::GOLD && level < 5) {
            throw GoldBeforeLevelFiveError();
        }
        rooms[level - 1].place_mineral_rock(x, y, std::move(rock));
    }
}

std::optional<MiningResult> Mine::mine_rock(const int level, const int x, const int y,
                                            const int duration, std::mt19937& generator, ItemInventory& destination) {
    check_valid_level(level);
    return rooms[level - 1].mine_rock(x, y, duration, generator, destination);
}
