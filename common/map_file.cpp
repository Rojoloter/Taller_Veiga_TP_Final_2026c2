#include "map_file.h"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace {

constexpr int FORMAT_VERSION = 1;  // invalida si no coincide con la versión del editor

// Nombre de cada tipo en el archivo.
const std::vector<std::pair<GroundType, std::string>> GROUND_NAMES = {
        {GroundType::GRASS, "grass"}, {GroundType::DIRT, "dirt"}, {GroundType::WATER, "water"},
        {GroundType::STONE, "stone"}, {GroundType::PATH, "path"}, {GroundType::WALL, "wall"},
};

const std::vector<std::pair<ObjectType, std::string>> OBJECT_NAMES = {
        {ObjectType::CABIN, "cabin"},
        {ObjectType::MARKET, "market"},
        {ObjectType::COMMUNITY_CENTER, "community_center"},
        {ObjectType::PIERRE, "pierre"},
        {ObjectType::MARNIE, "marnie"},
        {ObjectType::CLINT, "clint"},
        {ObjectType::ROBIN, "robin"},
        {ObjectType::STAIRS, "stairs"},
        {ObjectType::TREE, "tree"},
        {ObjectType::ROCK, "rock"},
        {ObjectType::FARM_GATE, "farm_gate"},
        {ObjectType::TOWN_GATE, "town_gate"},
        {ObjectType::MINE_ENTRANCE, "mine_entrance"},
        {ObjectType::CAVE_EXIT, "cave_exit"},
        {ObjectType::SPIKES, "spikes"},
        {ObjectType::FLAMETHROWER, "flamethrower"},
        {ObjectType::ENEMY_SPAWN, "enemy_spawn"},
        {ObjectType::ORE_SPAWN, "ore_spawn"},
};

template <typename T>
const std::string& type_to_name(T value, const std::vector<std::pair<T, std::string>>& names) {
    for (const auto& [type, name]: names) {
        if (type == value) {
            return name;
        }
    }
    throw std::invalid_argument("Tipo sin nombre en el archivo de mapa");
}

template <typename T>
T name_to_type(const std::string& text, const std::vector<std::pair<T, std::string>>& names) {
    for (const auto& [type, name]: names) {
        if (name == text) {
            return type;
        }
    }
    throw std::invalid_argument("Tipo desconocido en el mapa: " + text);
}

json zone_to_json(const Zone& zone) {
    json ground = json::array();
    for (int16_t y = 0; y < zone.get_height(); ++y) {
        json row = json::array();
        for (int16_t x = 0; x < zone.get_width(); ++x) {
            row.push_back(type_to_name(zone.get_ground(x, y), GROUND_NAMES));
        }
        ground.push_back(row);
    }

    json objects = json::array();
    std::transform(zone.get_objects().begin(), zone.get_objects().end(),
                   std::back_inserter(objects), [](const MapObject& object) {
                       return json{{"type", type_to_name(object.type, OBJECT_NAMES)},
                                   {"x", object.x},
                                   {"y", object.y}};
                   });

    return {{"width", zone.get_width()},
            {"height", zone.get_height()},
            {"ground", ground},
            {"objects", objects}};
}

Zone json_to_zone(const json& data, ZoneKind kind) {
    Zone zone(kind, data.at("width").get<uint16_t>(), data.at("height").get<uint16_t>());

    const json& ground = data.at("ground");
    if (ground.size() != zone.get_height()) {
        throw std::invalid_argument("La cantidad de filas no coincide con el alto");
    }
    for (int16_t y = 0; y < zone.get_height(); ++y) {
        const json& row = ground.at(y);
        if (row.size() != zone.get_width()) {
            throw std::invalid_argument("Una fila no coincide con el ancho");
        }
        for (int16_t x = 0; x < zone.get_width(); ++x) {
            zone.set_ground(x, y, name_to_type(row.at(x).get<std::string>(), GROUND_NAMES));
        }
    }

    for (const json& object: data.at("objects")) {
        zone.add_object({name_to_type(object.at("type").get<std::string>(), OBJECT_NAMES),
                         object.at("x").get<int16_t>(), object.at("y").get<int16_t>()});
    }
    return zone;
}

}  // namespace

std::string map_to_json(const Map& map) {
    // podria sacar la cueva pero es pequeño
    json cave = json::array();
    std::transform(map.cave.begin(), map.cave.end(), std::back_inserter(cave), zone_to_json);

    const json data = {{"version", FORMAT_VERSION},
                       {"name", map.name},
                       {"farm", zone_to_json(map.farm)},
                       {"town", zone_to_json(map.town)},
                       {"cave", cave}};
    return data.dump();  // toma el json y lo convierte a string
}

Map json_to_map(const std::string& text) {
    const json data = json::parse(text);  // toma el string y lo convierte a json
    if (data.at("version").get<int>() != FORMAT_VERSION) {
        throw std::invalid_argument("Versión de mapa no soportada");
    }

    Map map{data.at("name").get<std::string>(),
            json_to_zone(data.at("farm"), ZoneKind::FARM),
            json_to_zone(data.at("town"), ZoneKind::TOWN),
            {}};
    for (const json& level: data.at("cave")) {
        map.cave.push_back(json_to_zone(level, ZoneKind::CAVE));
    }
    return map;
}

void save_map(const Map& map, const std::string& path) {
    std::ofstream file(path);
    if (!file) {
        throw std::runtime_error("No se pudo abrir para escribir: " + path);
    }
    file << map_to_json(map);
}

Map load_map(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("No se pudo abrir: " + path);
    }
    std::stringstream content;
    content << file.rdbuf();
    return json_to_map(content.str());
}
