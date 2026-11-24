#include "cheat_handler.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <utility>

namespace {

// La vida y la energía viajan como u16: un tope para no desbordar.
constexpr int MAX_STAT = 9999;
constexpr int MAX_GOLD_CHANGE = 1000000;

// La lista de cheats que se muestra con /cheat (o con uno que no existe): uno
// por línea, con lo que hace.
const char* const HELP[] = {
        "Cheats disponibles:",
        "/cheat vida <n>: pone la vida en n",
        "/cheat energia <n>: pone la energía en n",
        "/cheat oro <n>: suma n de oro (con n negativo, resta)",
        "/cheat regar: riega todos los cultivos que piden agua",
        "/cheat set <cultivos|metales|animales|pelea|dinero>: completa ese set del centro "
        "comunitario",
        "/cheat set todos: completa todos los sets (y termina el juego)",
};

std::vector<TargetedEvent> system_answer(PlayerId id, std::string text) {
    return {to_player(id, ChatMessageEvent{ChatKind::SYSTEM, "", std::move(text)})};
}

std::vector<TargetedEvent> help(PlayerId id) {
    std::vector<TargetedEvent> lineas;
    std::transform(std::begin(HELP), std::end(HELP), std::back_inserter(lineas),
                   [id](const char* linea) {
                       return to_player(id, ChatMessageEvent{ChatKind::SYSTEM, "", linea});
                   });
    return lineas;
}

std::optional<int> parse_int(const std::string& text) {
    try {
        size_t used = 0;
        const int value = std::stoi(text, &used);
        if (used != text.size()) {
            return std::nullopt;
        }
        return value;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

}  // namespace

CheatHandler::CheatHandler(Game& game): game(game) {}

std::vector<TargetedEvent> CheatHandler::handle(PlayerId id, const std::string& args) {
    std::istringstream input(args);
    std::string name;
    input >> name;
    if (name == "regar") {
        return water_crops(id);
    }
    if (name == "set") {
        std::string set;
        input >> set;
        return complete_set(id, set);
    }
    if (name != "vida" && name != "energia" && name != "oro") {
        return help(id);
    }
    std::string value_text;
    input >> value_text;
    const std::optional<int> value = parse_int(value_text);
    if (!value) {
        return system_answer(id, "Falta un número: /cheat " + name + " <n>");
    }
    if (name == "vida") {
        return set_health(id, *value);
    }
    if (name == "energia") {
        return set_energy(id, *value);
    }
    return change_gold(id, *value);
}

std::vector<TargetedEvent> CheatHandler::set_health(PlayerId id, int value) {
    if (value < 0 || value > MAX_STAT) {
        return system_answer(id, "La vida va de 0 a " + std::to_string(MAX_STAT));
    }
    game.get_player(id).set_health(value);
    std::vector<TargetedEvent> events = system_answer(id, "Vida: " + std::to_string(value));
    events.push_back(to_player(id, game.get_status(id)));
    return events;
}

std::vector<TargetedEvent> CheatHandler::set_energy(PlayerId id, int value) {
    if (value < 0 || value > MAX_STAT) {
        return system_answer(id, "La energía va de 0 a " + std::to_string(MAX_STAT));
    }
    game.get_player(id).set_energy(value);
    std::vector<TargetedEvent> events = system_answer(id, "Energía: " + std::to_string(value));
    events.push_back(to_player(id, game.get_status(id)));
    return events;
}

std::vector<TargetedEvent> CheatHandler::change_gold(PlayerId id, int amount) {
    if (amount < -MAX_GOLD_CHANGE || amount > MAX_GOLD_CHANGE) {
        return system_answer(
                id, "El oro se cambia de a " + std::to_string(MAX_GOLD_CHANGE) + " como mucho");
    }
    Player& player = game.get_player(id);
    if (amount >= 0) {
        player.add_gold_coins(amount);
    } else {
        player.spend_gold_coins(std::min(-amount, player.get_gold_coins()));  // no baja de 0
    }
    std::vector<TargetedEvent> events =
            system_answer(id, "Oro: " + std::to_string(player.get_gold_coins()));
    events.push_back(to_player(id, game.get_status(id)));
    return events;
}

std::vector<TargetedEvent> CheatHandler::water_crops(PlayerId id) {
    Farm& farm = game.get_farm();
    std::vector<TargetedEvent> soil;
    for (int16_t y = 0; y < farm.get_height(); ++y) {
        for (int16_t x = 0; x < farm.get_width(); ++x) {
            if (farm.has_crop(x, y) && farm.needs_watering(x, y)) {
                farm.water_soil_block(x, y);
                soil.push_back(to_all(game.get_soil_state({x, y})));  // la tierra la ven todos
            }
        }
    }
    std::vector<TargetedEvent> events =
            system_answer(id, "Regué " + std::to_string(soil.size()) + " cultivos");
    events.insert(events.end(), soil.begin(), soil.end());
    return events;
}

std::vector<TargetedEvent> CheatHandler::complete_set(PlayerId id, const std::string& nombre) {
    // Cómo se nombra cada set en el cheat.
    static const std::map<std::string, CommunitySetType> SETS = {
            {"cultivos", CommunitySetType::CROPS},
            {"metales", CommunitySetType::MINERALS},
            {"animales", CommunitySetType::ANIMAL_PRODUCTS},
            {"pelea", CommunitySetType::COMBAT},
            {"dinero", CommunitySetType::MONEY}};
    CommunityCenter& centro = game.get_community_center();
    const int dia = game.get_time().day;
    if (nombre == "todos") {
        for (const auto& [_, set]: SETS) {
            centro.complete_set(set, id, dia);
        }
        return system_answer(id, "Completaste todos los sets del centro comunitario");
    }
    const auto set = SETS.find(nombre);
    if (set == SETS.end()) {
        return system_answer(id, "/cheat set <cultivos|metales|animales|pelea|dinero|todos>");
    }
    centro.complete_set(set->second, id, dia);
    return system_answer(id, "Completaste el set de " + nombre + " del centro comunitario");
}
