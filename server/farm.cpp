#include "farm.h"

#include "server_error.h"

Farm::Farm(int width, int height): width(width), height(height) {
    if (width <= 0 || height <= 0) {
        throw InvalidPositionError();
    }
    soil_blocks = std::vector(height, std::vector(width, Soil()));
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

void Farm::plant_crop(int x, int y, Crop crop) {
    check_valid_coordinates(x, y);
    soil_blocks[y][x].plant(crop);
}

void Farm::water_soil_block(int x, int y) {
    check_valid_coordinates(x, y);
    soil_blocks[y][x].water();
}

void Farm::harvest_soil_block(int x, int y) {
    check_valid_coordinates(x, y);
    soil_blocks[y][x].harvest();
}

void Farm::add_time(int time) {
    for (auto& row: soil_blocks) {
        for (Soil& block: row) {
            block.add_time(time);
        }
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
