#include "action_handler.h"

#include <algorithm>
#include <cstdlib>
#include <optional>

#include "game_logic/farm/crop_factory.h"
#include "game_logic/inventory/item.h"

namespace {

// Distancia máxima (en baldosas, también en diagonal) a la que se puede usar un objeto
constexpr int MAX_REACH = 1;

bool in_reach(Position from, Position to) {
    return std::abs(from.x - to.x) <= MAX_REACH && std::abs(from.y - to.y) <= MAX_REACH;
}

// El cultivo que da una semilla, o nullopt si el ítem no es una semilla.
std::optional<CropType> seed_crop(ItemType item) {
    switch (item) {
        case ItemType::STRAWBERRY_SEED:
            return CropType::STRAWBERRY;
        case ItemType::GREEN_ONION_SEED:
            return CropType::GREEN_ONION;
        case ItemType::POTATO_SEED:
            return CropType::POTATO;
        case ItemType::PUMPKIN_SEED:
            return CropType::PUMPKIN;
        default:
            return std::nullopt;
    }
}

ItemType harvested_item(CropType crop) {
    switch (crop) {
        case CropType::STRAWBERRY:
            return ItemType::STRAWBERRY;
        case CropType::GREEN_ONION:
            return ItemType::GREEN_ONION;
        case CropType::POTATO:
            return ItemType::POTATO;
        case CropType::PUMPKIN:
            return ItemType::PUMPKIN;
    }
    return ItemType::NONE;
}

bool has_empty_slot(const Inventory& inventory) {
    return std::any_of(inventory.begin(), inventory.end(),
                       [](const InventorySlot& slot) { return slot.item == ItemType::NONE; });
}

}  // namespace

ActionHandler::ActionHandler(Game& game): game(game) {}

std::vector<TargetedEvent> ActionHandler::use_item(PlayerId id, const UseItemCommand& command) {
    if (!game.can_act(id) || !in_reach(game.get_player_position(id), command.target)) {
        return {};
    }
    const InventorySlot slot = game.get_inventory(id).at(command.slot);
    switch (slot.item) {
        case ItemType::SHOVEL:
            return till(id, command.target);
        case ItemType::WATERING_CAN:
            return water(id, command.target);
        case ItemType::STRAWBERRY_SEED:
        case ItemType::GREEN_ONION_SEED:
        case ItemType::POTATO_SEED:
        case ItemType::PUMPKIN_SEED:
            return plant(id, command.slot, *seed_crop(slot.item), command.target);
        case ItemType::PICKAXE:  // TODO: picar rocas en la caverna
        case ItemType::SWORD:    // TODO: atacar enemigos
        case ItemType::BED:      // TODO: colocar en la granja (decoración)
        case ItemType::CHEST:
        case ItemType::STRAWBERRY:  // productos: no se usan sobre baldosas
        case ItemType::GREEN_ONION:
        case ItemType::POTATO:
        case ItemType::PUMPKIN:
        case ItemType::COAL:
        case ItemType::LAPIS_LAZULI:
        case ItemType::SILVER:
        case ItemType::GOLD:
        case ItemType::MILK:
        case ItemType::EGG:
        case ItemType::NONE:
            return {};
    }
    return {};
}

std::vector<TargetedEvent> ActionHandler::till(PlayerId id, Position target) {
    const Zone& zone = game.get_player_zone(id);
    Farm& farm = game.get_farm();
    if (!can_till(zone, target.x, target.y) || farm.is_soil_treated(target.x, target.y)) {
        return {};
    }
    farm.treat_soil_block(target.x, target.y);
    // TODO: descontar energía al jugador.
    return {to_all(soil_state(target))};
}

std::vector<TargetedEvent> ActionHandler::water(PlayerId id, Position target) {
    const Zone& zone = game.get_player_zone(id);
    Farm& farm = game.get_farm();
    if (zone.get_kind() != ZoneKind::FARM || !zone.can_walk(target.x, target.y) ||
        !farm.has_crop(target.x, target.y)) {
        return {};
    }
    farm.water_soil_block(target.x, target.y);
    // TODO: descontar energía al jugador.
    return {to_all(soil_state(target))};
}

std::vector<TargetedEvent> ActionHandler::farm_soil_snapshot(PlayerId id) const {
    const Farm& farm = game.get_farm();
    std::vector<TargetedEvent> eventos;
    for (int16_t y = 0; y < farm.get_height(); ++y) {
        for (int16_t x = 0; x < farm.get_width(); ++x) {
            if (farm.is_soil_treated(x, y)) {
                eventos.push_back(to_player(id, soil_state({x, y})));
            }
        }
    }
    return eventos;
}

SoilUpdatedEvent ActionHandler::soil_state(Position target) const {
    const Farm& farm = game.get_farm();
    const std::optional<CropType> crop = farm.get_crop_type(target.x, target.y);
    return SoilUpdatedEvent{target,
                            farm.is_soil_treated(target.x, target.y),
                            crop.has_value(),
                            farm.needs_watering(target.x, target.y),
                            farm.is_ready_to_harvest(target.x, target.y),
                            crop.value_or(CropType::STRAWBERRY)};
}

std::vector<TargetedEvent> ActionHandler::plant(PlayerId id, uint8_t slot, CropType crop, Position target) {
    const Zone& zone = game.get_player_zone(id);
    Farm& farm = game.get_farm();
    if (zone.get_kind() != ZoneKind::FARM || !zone.can_walk(target.x, target.y) ||
    !farm.is_soil_treated(target.x, target.y) || farm.has_crop(target.x, target.y)) {
        return {};
    }
    farm.plant_crop(target.x, target.y, make_crop(crop));
    game.remove_item(id, slot);
    // TODO: descontar energía al jugador.
    // La tierra la ven todos; el inventario, solo el que plantó.
    return {to_all(soil_state(target)), to_player(id, InventoryUpdatedEvent{game.get_inventory(id)})};
}

std::vector<TargetedEvent> ActionHandler::interact(PlayerId id, const InteractCommand& command) {
    if (!game.can_act(id) || !in_reach(game.get_player_position(id), command.target)) {
        return {};
    }
    const Zone& zone = game.get_player_zone(id);
    if (zone.get_kind() == ZoneKind::FARM && zone.can_walk(command.target.x, command.target.y) &&
        game.get_farm().is_ready_to_harvest(command.target.x, command.target.y)) {
        return harvest(id, command.target);
    }
    // TODO: animales, comerciantes, cama.
    return {};
}

std::vector<TargetedEvent> ActionHandler::harvest(PlayerId id, Position target) {
    // Se chequea antes: al cosechar, el cultivo sale de la tierra.
    if (!has_empty_slot(game.get_inventory(id))) {
        return {};  // TODO: avisarle con un ChatMessageEvent SYSTEM ("inventario lleno")
    }
    const std::optional<HarvestedCrop> crop =
            game.get_farm().harvest_soil_block(target.x, target.y, game.get_generator());
    if (!crop) {
        return {};
    }
    game.add_item(id, Item(harvested_item(crop->type), crop->quality), 1);
    // TODO: descontar energía al jugador.
    return {to_all(soil_state(target)),
            to_player(id, InventoryUpdatedEvent{game.get_inventory(id)})};
}
