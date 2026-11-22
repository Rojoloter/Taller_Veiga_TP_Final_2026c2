#include "farm.h"
#include <cmath>
#include "../../server_error.h"
#include <utility>

Farm::Farm(const int width, const int height, const int cabin_width, const int cabin_height):
width(width), height(height), cabin(cabin_width, cabin_height) {
    if (width <= 0 || height <= 0) {
        throw InvalidPositionError();
    }
    soil_blocks.resize(height);
    for (auto& row : soil_blocks) {
        row.resize(width);
    }
}

void Farm::check_available_space(const Furniture& furniture, const Zone& farm_map) const {
    const WorldPosition position = furniture.get_position();
    if (farm_map.get_kind() != ZoneKind::FARM || position.x < 0 || position.y < 0 ||
        position.x + furniture.get_width() > width || position.y + furniture.get_height() > height) {
        throw InvalidPositionError();
    }
    const int first_x = static_cast<int>(std::floor(position.x));
    const int first_y = static_cast<int>(std::floor(position.y));
    for (int y = first_y; y < position.y + furniture.get_height(); y++) {
        for (int x = first_x; x < position.x + furniture.get_width(); x++) {
            if (!farm_map.can_walk(x, y) || soil_blocks[y][x].has_crop()) {
                throw OccupiedPositionError();
            }
        }
    }
    for (const Chest& chest : chests) {
        if (furniture.overlaps(chest)) {
            throw OccupiedPositionError();
        }
    }
    for (const Decoration& decoration : decorations) {
        if (furniture.overlaps(decoration)) {
            throw OccupiedPositionError();
        }
    }
}

void Farm::check_no_furniture(const int x, const int y) const {
    for (const Chest& chest : chests) {
        if (chest.occupies_tile(x, y)) {
            throw OccupiedPositionError();
        }
    }
    for (const Decoration& decoration : decorations) {
        if (decoration.occupies_tile(x, y)) {
            throw OccupiedPositionError();
        }
    }
}

void Farm::check_valid_coordinates(const int x, const int y) const{
    if (x < 0 || x >= width || y < 0 || y >= height) {
        throw InvalidPositionError();
    }
}

void Farm::treat_soil_block(const int x, const int y) {
    check_valid_coordinates(x, y);
    check_no_furniture(x, y);
    soil_blocks[y][x].treat_soil();
}

void Farm::plant_crop(const int x, const int y, std::unique_ptr<Crop> crop) {
    check_valid_coordinates(x, y);
    check_no_furniture(x, y);
    soil_blocks[y][x].plant(std::move(crop));
}

void Farm::water_soil_block(const int x, const int y) {
    check_valid_coordinates(x, y);
    soil_blocks[y][x].water();
}

std::optional<HarvestedCrop> Farm::harvest_soil_block(const int x, const int y, std::mt19937& generator) {
    check_valid_coordinates(x, y);
    std::uniform_real_distribution<double> distribution(0.8, 1.2);
    const double random_mult = distribution(generator);
    return soil_blocks[y][x].harvest(random_mult);
}

void Farm::add_time(const int time) {
    if (time < 0) {
        throw InvalidTimeError();
    }
    for (auto& row: soil_blocks) {
        for (Soil& block: row) {
            block.add_time(time);
        }
    }
    for (Cow& cow: cows) {
        cow.add_time(time);
    }
    for (Chicken& chicken: chickens) {
        chicken.add_time(time);
    }
}

bool Farm::is_soil_treated(const int x, const int y) const {
    check_valid_coordinates(x, y);
    return soil_blocks[y][x].is_soil_treated();
}

bool Farm::has_crop(const int x, const int y) const {
    check_valid_coordinates(x, y);
    return soil_blocks[y][x].has_crop();
}

bool Farm::needs_watering(const int x, const int y) const {
    check_valid_coordinates(x, y);
    return soil_blocks[y][x].needs_watering();
}

bool Farm::is_ready_to_harvest(const int x, const int y) const {
    check_valid_coordinates(x, y);
    return soil_blocks[y][x].is_ready_to_harvest();
}

void Farm::add_cow() {
    if (cows.size() >= MAX_COWS_ALLOWED) {
        throw MaxAnimalsError();
    }
    Cow new_cow = Cow();
    cows.push_back(std::move(new_cow));
}

void Farm::add_chicken() {
    if (chickens.size() >= MAX_CHICKENS_ALLOWED) {
        throw MaxAnimalsError();
    }
    Chicken new_chicken = Chicken();
    chickens.push_back(std::move(new_chicken));
}

int Farm::get_available_eggs(const uint8_t index) const {
    if (index >= chickens.size()) {
        throw InvalidIndexError();
    }
    return chickens[index].get_available_eggs();
}

void Farm::collect_chicken_eggs(const uint8_t index) {
    if (index >= chickens.size()) {
        throw InvalidIndexError();
    }
    chickens[index].collect_eggs();
}

bool Farm::is_cow_ready_to_milk(const uint8_t index) const {
    if (index >= cows.size()) {
        throw InvalidIndexError();
    }
    return cows[index].is_ready_to_milk();
}

void Farm::collect_cow_milk(const uint8_t index) {
    if (index >= cows.size()) {
        throw InvalidIndexError();
    }
    cows[index].collect_milk();
}

void Farm::remove_cow(const int index) {
    if (index < 0 || static_cast<std::size_t>(index) >= cows.size()) {
        throw InvalidIndexError();
    }
    cows.erase(cows.begin() + index);
}

void Farm::remove_chicken(const int index) {
    if (index < 0 || static_cast<std::size_t>(index) >= chickens.size()) {
        throw InvalidIndexError();
    }
    chickens.erase(chickens.begin() + index);
}

bool Farm::can_add_cow() const {
    return cows.size() < MAX_COWS_ALLOWED;
}

bool Farm::can_add_chicken() const {
    return chickens.size() < MAX_CHICKENS_ALLOWED;
}

int Farm::get_width() const {
    return width;
}

int Farm::get_height() const {
    return height;
}

std::optional<CropType> Farm::get_crop_type(const int x, const int y) const {
    check_valid_coordinates(x, y);
    return soil_blocks[y][x].get_crop_type();
}

int Farm::get_cow_count() const { return static_cast<int>(cows.size()); }
int Farm::get_chicken_count() const { return static_cast<int>(chickens.size()); }

void Farm::place_chest(Chest chest, const Zone& farm_map) {
    check_available_space(chest, farm_map);
    chests.push_back(std::move(chest));
}

void Farm::place_decoration(Decoration decoration, const Zone& farm_map) {
    check_available_space(decoration, farm_map);
    decorations.push_back(std::move(decoration));
}

Chest& Farm::get_chest(const int index) {
    if (index < 0 || static_cast<std::size_t>(index) >= chests.size()) {
        throw InvalidIndexError();
    }
    return chests[index];
}

Cabin& Farm::get_cabin() {
    return cabin;
}
