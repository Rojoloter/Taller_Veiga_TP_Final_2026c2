#include "cheat_handler.h"

#include <algorithm>
#include <optional>
#include <sstream>
#include <utility>

namespace {

// La vida y la energía viajan como u16: un tope para no desbordar.
constexpr int MAX_STAT = 9999;
constexpr int MAX_GOLD_CHANGE = 1000000;

const char* const HELP =
        "Cheats: /cheat vida <n>, /cheat energia <n>, /cheat oro <n> (negativo para restar), "
        "/cheat regar";

std::vector<TargetedEvent> system_answer(PlayerId id, std::string text) {
    return {to_player(id, ChatMessageEvent{ChatKind::SYSTEM, "", std::move(text)})};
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
    if (name != "vida" && name != "energia" && name != "oro") {
        return system_answer(id, HELP);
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
        return system_answer(id, "El oro se cambia de a " + std::to_string(MAX_GOLD_CHANGE) +
                                         " como mucho");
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
