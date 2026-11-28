#include "map.h"

#include <stdexcept>
#include <string>
#include <vector>

const Zone& get_zone(const Map& map, ZoneId id) {
    switch (id.kind) {
        case ZoneKind::FARM:
            return map.farm;
        case ZoneKind::TOWN:
            return map.town;
        case ZoneKind::CAVE:
            return map.cave.at(id.level);
        case ZoneKind::CABIN:
            return map.cabin;
    }
    throw std::invalid_argument("zona inválida");
}

std::optional<ExitDestination> exit_destination(ObjectType type, ZoneId from) {
    switch (type) {
        case ObjectType::FARM_GATE:
            return ExitDestination{{ZoneKind::TOWN}, ObjectType::TOWN_GATE};
        case ObjectType::TOWN_GATE:
            return ExitDestination{{ZoneKind::FARM}, ObjectType::FARM_GATE};
        case ObjectType::MINE_ENTRANCE:
            return ExitDestination{{ZoneKind::CAVE, 0}, ObjectType::CAVE_EXIT};
        case ObjectType::CAVE_EXIT:
            return ExitDestination{{ZoneKind::TOWN}, ObjectType::MINE_ENTRANCE};
        case ObjectType::STAIRS:
            if (from.level + 1u >= CAVE_LEVELS) {
                return std::nullopt;
            }
            return ExitDestination{{ZoneKind::CAVE, static_cast<uint8_t>(from.level + 1)},
                                   ObjectType::CAVE_EXIT};
        case ObjectType::CABIN:
        case ObjectType::MARKET:
        case ObjectType::COMMUNITY_CENTER:
        case ObjectType::PIERRE:
        case ObjectType::MARNIE:
        case ObjectType::CLINT:
        case ObjectType::ROBIN:
        case ObjectType::TREE:
        case ObjectType::ROCK:
        case ObjectType::SPIKES:
        case ObjectType::FLAMETHROWER:
        case ObjectType::ENEMY_SPAWN:
        case ObjectType::ORE_SPAWN:
        case ObjectType::CABIN_EXIT:
            return std::nullopt;
    }
    return std::nullopt;
}

namespace {

// Regla: `type` tiene que aparecer exactamente una vez en la zona.
ValidationCheck require_one(const Zone& zone, ObjectType type, const std::string& where,
                            const std::string& what) {
    const size_t n = zone.count(type);
    std::string error;
    if (n == 0) {
        error = where + ": falta " + what;
    } else if (n > 1) {
        error = where + ": hay más de un/a " + what;
    }
    return {where + ": " + what, error};
}

// Regla: tiene que haber al menos un `type` en la zona.
ValidationCheck require_some(const Zone& zone, ObjectType type, const std::string& where,
                             const std::string& what) {
    const bool ok = zone.count(type) > 0;
    return {where + ": " + what, ok ? "" : where + ": falta " + what};
}

}  // namespace

std::vector<ValidationCheck> check_map(const Map& map) {
    std::vector<ValidationCheck> checks;

    checks.push_back({"Nombre del mundo", map.name.empty() ? "El mundo no tiene nombre" : ""});

    checks.push_back(require_one(map.farm, ObjectType::CABIN, "Granja", "la cabaña"));
    checks.push_back(require_one(map.farm, ObjectType::FARM_GATE, "Granja", "la salida al pueblo"));

    checks.push_back(require_one(map.town, ObjectType::MARKET, "Pueblo", "el mercado"));
    checks.push_back(
            require_one(map.town, ObjectType::COMMUNITY_CENTER, "Pueblo", "el centro comunitario"));
    checks.push_back(require_one(map.town, ObjectType::PIERRE, "Pueblo", "Pierre"));
    checks.push_back(require_one(map.town, ObjectType::MARNIE, "Pueblo", "Marnie"));
    checks.push_back(require_one(map.town, ObjectType::CLINT, "Pueblo", "Clint"));
    checks.push_back(require_one(map.town, ObjectType::ROBIN, "Pueblo", "Robin"));
    checks.push_back(
            require_one(map.town, ObjectType::TOWN_GATE, "Pueblo", "la salida a la granja"));
    checks.push_back(
            require_one(map.town, ObjectType::MINE_ENTRANCE, "Pueblo", "la entrada a la mina"));

    const bool right_levels = map.cave.size() == CAVE_LEVELS;
    checks.push_back({"Caverna: " + std::to_string(CAVE_LEVELS) + " niveles",
                      right_levels ?
                              "" :
                              "Caverna: tiene " + std::to_string(map.cave.size()) +
                                      " niveles y tienen que ser " + std::to_string(CAVE_LEVELS)});

    for (size_t i = 0; i < map.cave.size(); ++i) {
        const std::string level = "Caverna, nivel " + std::to_string(i + 1);
        // El último nivel no tiene siguiente: no necesita escalera.
        if (i + 1 < CAVE_LEVELS) {
            checks.push_back(require_one(map.cave[i], ObjectType::STAIRS, level, "la escalera"));
        }
        checks.push_back(
                require_one(map.cave[i], ObjectType::CAVE_EXIT, level, "la salida de la mazmorra"));
        checks.push_back(
                require_some(map.cave[i], ObjectType::ENEMY_SPAWN, level, "un spawn de enemigos"));
        checks.push_back(
                require_some(map.cave[i], ObjectType::ORE_SPAWN, level, "un spawn de minerales"));
    }

    return checks;
}

std::vector<std::string> validate(const Map& map) {
    std::vector<std::string> errors;
    for (const ValidationCheck& check: check_map(map)) {
        if (!check.ok()) {
            errors.push_back(check.error);
        }
    }
    return errors;
}
