#include "farm.h"

#include "../../server_error.h"
#include <utility>

Farm::Farm(const int width, const int height): width(width), height(height) {
    if (width <= 0 || height <= 0) {
        throw InvalidPositionError();
    }
    soil_blocks.resize(height);
    for (auto& row : soil_blocks) {
        row.resize(width);
    }
}

void Farm::check_valid_coordinates(int x, int y) const{
    if (x < 0 || x >= width || y < 0 || y >= height) {
        throw InvalidPositionError();
    }
}

void Farm::treat_soil_block(int x, int y) {
    check_valid_coordinates(x, y);
    soil_blocks[y][x].treat_soil();
}

void Farm::plant_crop(int x, int y, std::unique_ptr<Crop> crop) {
    check_valid_coordinates(x, y);
    soil_blocks[y][x].plant(std::move(crop));
}

void Farm::water_soil_block(int x, int y) {
    check_valid_coordinates(x, y);
    soil_blocks[y][x].water();
}

std::optional<HarvestedCrop> Farm::harvest_soil_block(int x, int y) {
    check_valid_coordinates(x, y);
    return soil_blocks[y][x].harvest();
}

void Farm::add_time(int time) {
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

bool Farm::is_soil_treated(int x, int y) const {
    check_valid_coordinates(x, y);
    return soil_blocks[y][x].is_soil_treated();
}

bool Farm::has_crop(int x, int y) const {
    check_valid_coordinates(x, y);
    return soil_blocks[y][x].has_crop();
}

bool Farm::needs_watering(int x, int y) const {
    check_valid_coordinates(x, y);
    return soil_blocks[y][x].needs_watering();
}

bool Farm::is_ready_to_harvest(int x, int y) const {
    check_valid_coordinates(x, y);
    return soil_blocks[y][x].is_ready_to_harvest();
}

void Farm::add_cow() {
    if (cows.size() >= MAX_COWS_ALLOWED) {
        throw MaxAnimalsError();
    }
    const Cow new_cow = Cow();
    cows.push_back(new_cow);
}

void Farm::add_chicken() {
    if (chickens.size() >= MAX_CHICKENS_ALLOWED) {
        throw MaxAnimalsError();
    }
    const Chicken new_chicken = Chicken();
    chickens.push_back(new_chicken);
}

int Farm::get_available_eggs(uint8_t index) const {
    if (index >= chickens.size()) {
        throw InvalidIndexError();
    }
    return chickens[index].get_available_eggs();
}

int Farm::collect_chicken_eggs(uint8_t index) {
    if (index >= chickens.size()) {
        throw InvalidIndexError();
    }
    return chickens[index].collect_eggs();
}

bool Farm::is_cow_ready_to_milk(uint8_t index) const {
    if (index >= cows.size()) {
        throw InvalidIndexError();
    }
    return cows[index].is_ready_to_milk();
}

int Farm::collect_cow_milk(uint8_t index) {
    if (index >= cows.size()) {
        throw InvalidIndexError();
    }
    return cows[index].collect_milk();
}
