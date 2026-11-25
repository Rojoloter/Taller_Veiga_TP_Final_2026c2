#include "animal_serialize.h"
#include <cstdint>
#include "../server_error.h"

nlohmann::json AnimalSerializer::chicken_to_json(const ChickenSaveData& data) {
    return {
        {"id", data.id},
        {"position", {
                {"x", data.position.x},
                {"y", data.position.y}
        }},
        {"time_since_last_production", data.time_since_last_production},
        {"available_eggs", data.available_eggs}
    };
}

nlohmann::json AnimalSerializer::cow_to_json(const CowSaveData& data) {
    return {
        {"id", data.id},
        {"position", {
                {"x", data.position.x},
                {"y", data.position.y}
        }},
        {"time_since_last_production", data.time_since_last_production}
    };
}

int AnimalSerializer::read_integer(const nlohmann::json& value) {
    if (!value.is_number_integer()) {
        throw InvalidItemError();
    }
    return value.get<int>();
}

uint16_t AnimalSerializer::read_id(const nlohmann::json& value) {
    const int id = read_integer(value);
    if (id < 0 || id > UINT16_MAX) {
        throw InvalidIndexError();
    }
    return static_cast<uint16_t>(id);
}

Position AnimalSerializer::read_position(const nlohmann::json& json) {
    const int x = read_integer(json.at("x"));
    const int y = read_integer(json.at("y"));
    if (x < INT16_MIN || x > INT16_MAX || y < INT16_MIN || y > INT16_MAX) {
        throw InvalidPositionError();
    }
    return Position{
        static_cast<int16_t>(x),
        static_cast<int16_t>(y)
    };
}

ChickenSaveData AnimalSerializer::chicken_from_json(
    const nlohmann::json& json) {
    return ChickenSaveData{
        .id = read_id(json.at("id")),
        .position = read_position(json.at("position")),
        .time_since_last_production = read_integer(json.at("time_since_last_production")),
        .available_eggs = read_integer(json.at("available_eggs"))
    };
}

CowSaveData AnimalSerializer::cow_from_json(
    const nlohmann::json& json) {
    return CowSaveData{
        .id = read_id(json.at("id")),
        .position = read_position(json.at("position")),
        .time_since_last_production = read_integer(json.at("time_since_last_production"))
    };
}
