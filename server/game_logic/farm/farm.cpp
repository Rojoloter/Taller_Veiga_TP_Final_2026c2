#include "farm.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>

#include "../../server_error.h"

Farm::Farm(const int width, const int height, const int cabin_width, const int cabin_height):
        width(width), height(height), cabin(cabin_width, cabin_height) {
    if (width <= 0 || height <= 0) {
        throw InvalidPositionError();
    }
    soil_blocks.resize(height);
    for (auto& row: soil_blocks) {
        row.resize(width);
    }
    // Por defecto los animales pueden ir a cualquier baldosa (el Game después
    // define un pastoreo con las baldosas caminables del mapa).
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            pastoreo.push_back(Position{static_cast<int16_t>(x), static_cast<int16_t>(y)});
        }
    }
}

void Farm::set_pasture(std::vector<Position> baldosas) { pastoreo = std::move(baldosas); }

std::optional<Position> Farm::free_pasture_tile() const {
    const auto libre = std::find_if(pastoreo.begin(), pastoreo.end(), [this](Position baldosa) {
        return !is_soil_treated(baldosa.x, baldosa.y) && !has_animal_at(baldosa) &&
               !has_furniture_at(baldosa.x, baldosa.y);
    });
    if (libre == pastoreo.end()) {
        return std::nullopt;
    }
    return *libre;
}

std::optional<int> Farm::find_cow_at(Position baldosa) const {
    const auto it = std::find_if(cows.begin(), cows.end(),
                                 [baldosa](const Cow& vaca) { return vaca.is_at(baldosa); });
    if (it == cows.end()) {
        return std::nullopt;
    }
    return static_cast<int>(it - cows.begin());
}

std::optional<int> Farm::find_chicken_at(Position baldosa) const {
    const auto it =
            std::find_if(chickens.begin(), chickens.end(),
                         [baldosa](const Chicken& gallina) { return gallina.is_at(baldosa); });
    if (it == chickens.end()) {
        return std::nullopt;
    }
    return static_cast<int>(it - chickens.begin());
}

bool Farm::has_animal_at(Position baldosa) const {
    return find_cow_at(baldosa).has_value() || find_chicken_at(baldosa).has_value();
}

void Farm::check_available_space(const Furniture& furniture, const Zone& farm_map) const {
    const WorldPosition position = furniture.get_position();
    if (farm_map.get_kind() != ZoneKind::FARM || position.x < 0 || position.y < 0 ||
        position.x + furniture.get_width() > width ||
        position.y + furniture.get_height() > height) {
        throw InvalidPositionError();
    }
    const int first_x = static_cast<int>(std::floor(position.x));
    const int first_y = static_cast<int>(std::floor(position.y));
    for (int y = first_y; y < position.y + furniture.get_height(); y++) {
        for (int x = first_x; x < position.x + furniture.get_width(); x++) {
            if (!farm_map.can_walk(x, y) || soil_blocks[y][x].has_crop() ||
                has_animal_at({static_cast<int16_t>(x), static_cast<int16_t>(y)})) {
                throw OccupiedPositionError();
            }
        }
    }
    const auto se_superpone = [&furniture](const Furniture& otro) {
        return furniture.overlaps(otro);
    };
    if (std::any_of(chests.begin(), chests.end(), se_superpone) ||
        std::any_of(decorations.begin(), decorations.end(), se_superpone)) {
        throw OccupiedPositionError();
    }
}

void Farm::check_no_furniture(const int x, const int y) const {
    if (has_furniture_at(x, y)) {
        throw OccupiedPositionError();
    }
}

void Farm::check_valid_coordinates(const int x, const int y) const {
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

std::optional<HarvestedCrop> Farm::harvest_soil_block(const int x, const int y,
                                                      std::mt19937& generator) {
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
    const std::optional<Position> lugar = free_pasture_tile();
    if (static_cast<int>(cows.size()) >= max_cows || !lugar) {
        throw MaxAnimalsError();
    }
    cows.push_back(Cow(proximo_id++, *lugar));
}

void Farm::add_chicken() {
    const std::optional<Position> lugar = free_pasture_tile();
    if (static_cast<int>(chickens.size()) >= max_chickens || !lugar) {
        throw MaxAnimalsError();
    }
    chickens.push_back(Chicken(proximo_id++, *lugar));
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
    return static_cast<int>(cows.size()) < max_cows && free_pasture_tile().has_value();
}

bool Farm::can_add_chicken() const {
    return static_cast<int>(chickens.size()) < max_chickens && free_pasture_tile().has_value();
}

int Farm::get_width() const { return width; }

int Farm::get_height() const { return height; }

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

Cabin& Farm::get_cabin() { return cabin; }
const Cabin& Farm::get_cabin() const { return cabin; }

bool Farm::has_furniture_at(const int x, const int y) const {
    const auto ocupa = [x, y](const Furniture& mueble) { return mueble.occupies_tile(x, y); };
    return std::any_of(chests.begin(), chests.end(), ocupa) ||
           std::any_of(decorations.begin(), decorations.end(), ocupa);
}

bool Farm::blocks_movement_at(const int x, const int y) const {
    const auto ocupa = [x, y](const Furniture& mueble) { return mueble.occupies_tile(x, y); };
    if (std::any_of(chests.begin(), chests.end(), ocupa)) {
        return true;
    }
    return std::any_of(decorations.begin(), decorations.end(), [x, y](const Decoration& deco) {
        return deco.occupies_tile(x, y) && !is_walkable_furniture(deco.get_type());
    });
}

void Farm::set_animal_limits(const int vacas, const int gallinas) {
    max_cows = vacas;
    max_chickens = gallinas;
}
