#include "server/handlers/action_handler.h"

#include <algorithm>
#include <cstdlib>
#include <optional>
#include <string>
#include <utility>

#include "common/game/furniture_rules.h"
#include "common/map/map.h"
#include "common/messages/player_events.h"
#include "server/game_logic/farm/crop_factory.h"
#include "server/game_logic/inventory/item.h"

#include "server/server_error.h"

namespace {

// Distancia máxima (en baldosas, también en diagonal) a la que se puede usar un objeto
constexpr int MAX_REACH = 1;

// Cuánto pica cada golpe (ms de "tiempo de minado" de la roca): el carbón sale
// de un golpe, el lapislázuli de 3, la plata de 6 y el oro de 12.
// TODO: sacar del .toml.
constexpr int PICKAXE_HIT_MS = 500;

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

// Un aviso del sistema en el chat, solo para ese jugador. Para lo que, si no,
// pasaría en silencio (un mueble que no se pudo poner, el inventario lleno...).
TargetedEvent system_notice(PlayerId id, const std::string& text) {
    return to_player(id, ChatMessageEvent{ChatKind::SYSTEM, "", text});
}

std::string no_room_message(FurnitureSize size) {
    if (size.width == 1 && size.height == 1) {
        return "No hay lugar para el mueble ahí.";
    }
    return "No hay lugar ahí: el mueble ocupa " + std::to_string(size.width) + "x" +
           std::to_string(size.height) +
           " baldosas desde la que elegiste hacia la derecha y abajo, y alguna está ocupada.";
}

}  // namespace

ActionHandler::ActionHandler(Game& game, Market& market): game(game), market(market) {}

std::optional<TargetedEvent> ActionHandler::tool_used(PlayerId id,
                                                      const UseItemCommand& command) const {
    if (!game.can_act(id)) {
        return std::nullopt;
    }
    const ItemType item = game.get_inventory(id).at(command.slot).item;
    switch (item) {
        case ItemType::PICKAXE:
        case ItemType::WATERING_CAN:
        case ItemType::SHOVEL:
        case ItemType::SWORD:
            return to_all(PlayerActionEvent{id, item, command.target});
        default:
            return std::nullopt;
    }
}

std::vector<TargetedEvent> ActionHandler::use_item(PlayerId id, const UseItemCommand& command) {
    if (!game.can_act(id)) {
        return {};
    }
    const InventorySlot slot = game.get_inventory(id).at(command.slot);
    if (!in_reach(game.get_player_position(id), command.target)) {
        if (is_furniture(slot.item)) {
            return {system_notice(id, "Acercate más para poner el mueble.")};
        }
        return {};
    }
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
        case ItemType::BED:
        case ItemType::CHEST:
        case ItemType::CHAIR:
        case ItemType::TABLE:
        case ItemType::LAMP:
        case ItemType::RUG:
        case ItemType::PLANT:
        case ItemType::BOOKCASE:
        case ItemType::PAINTING:
            return place_furniture(id, command.slot, slot.item, command.target);
        case ItemType::PICKAXE:
            return mine_rock(id, command.target);
        case ItemType::SWORD:
            return attack(id, command.target);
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
    if (!can_till(zone, target.x, target.y) || farm.is_soil_treated(target.x, target.y) ||
        farm.has_animal_at(target)) {
        return {};  // Debajo de un animal no se ara.
    }
    farm.treat_soil_block(target.x, target.y);
    return {to_all(game.get_soil_state(target)),
            spend_action_energy(id, game.get_config().energy.till)};
}

std::vector<TargetedEvent> ActionHandler::water(PlayerId id, Position target) {
    const Zone& zone = game.get_player_zone(id);
    Farm& farm = game.get_farm();
    if (zone.get_kind() != ZoneKind::FARM || !zone.can_walk(target.x, target.y) ||
        !farm.has_crop(target.x, target.y)) {
        return {};
    }
    farm.water_soil_block(target.x, target.y);
    return {to_all(game.get_soil_state(target)),
            spend_action_energy(id, game.get_config().energy.water)};
}

std::vector<TargetedEvent> ActionHandler::farm_soil_snapshot(PlayerId id) const {
    const Farm& farm = game.get_farm();
    std::vector<TargetedEvent> events;
    for (int16_t y = 0; y < farm.get_height(); ++y) {
        for (int16_t x = 0; x < farm.get_width(); ++x) {
            if (farm.is_soil_treated(x, y)) {
                events.push_back(to_player(id, game.get_soil_state({x, y})));
            }
        }
    }
    return events;
}

std::vector<TargetedEvent> ActionHandler::plant(PlayerId id, uint8_t slot, CropType crop,
                                                Position target) {
    const Zone& zone = game.get_player_zone(id);
    Farm& farm = game.get_farm();
    if (zone.get_kind() != ZoneKind::FARM || !zone.can_walk(target.x, target.y) ||
        !farm.is_soil_treated(target.x, target.y) || farm.has_crop(target.x, target.y)) {
        return {};
    }
    farm.plant_crop(target.x, target.y, make_crop(crop, game.get_config().crops.at(crop)));
    game.remove_item(id, slot);
    // La tierra la ven todos; el inventario, solo el que plantó.
    return {to_all(game.get_soil_state(target)),
            to_player(id, InventoryUpdatedEvent{game.get_inventory(id)}),
            spend_action_energy(id, game.get_config().energy.plant)};
}

std::vector<TargetedEvent> ActionHandler::interact(PlayerId id, const InteractCommand& command) {
    if (!game.can_act(id) || !in_reach(game.get_player_position(id), command.target)) {
        return {};
    }
    const Zone& zone = game.get_player_zone(id);
    const std::optional<MapObject> object = zone.object_at(command.target.x, command.target.y);
    if (object && Market::is_merchant(object->type)) {
        return market.greet(id, object->type);
    }
    if (zone.get_kind() == ZoneKind::FARM && zone.can_walk(command.target.x, command.target.y) &&
        game.get_farm().is_ready_to_harvest(command.target.x, command.target.y)) {
        return harvest(id, command.target);
    }
    if (zone.get_kind() == ZoneKind::FARM && game.get_farm().has_animal_at(command.target)) {
        return collect_from_animal(id, command.target);
    }
    if (zone.get_kind() == ZoneKind::CAVE) {
        return open_mine_chest(id, command.target);
    }
    return {};
}

std::vector<TargetedEvent> ActionHandler::collect_from_animal(PlayerId id, Position target) {
    Farm& farm = game.get_farm();
    const std::optional<int> cow = farm.find_cow_at(target);
    const std::optional<int> chicken = farm.find_chicken_at(target);
    const auto has_product = [&farm, cow, chicken]() {
        return cow ? farm.is_cow_ready_to_milk(static_cast<uint8_t>(*cow)) :
                     farm.get_available_eggs(static_cast<uint8_t>(*chicken)) > 0;
    };
    if (!has_product()) {
        return {};
    }
    try {
        // Player suma la leche o los huevos a su inventario y se los saca al animal.
        if (cow) {
            game.get_player(id).collect_milk_from(farm, static_cast<uint8_t>(*cow));
        } else {
            game.get_player(id).collect_eggs_from(farm, static_cast<uint8_t>(*chicken));
        }
    } catch (const FullInventoryError&) {
        return {system_notice(id, cow ? "Tenés el inventario lleno: no podés ordeñar la vaca." :
                                        "Tenés el inventario lleno: no podés juntar los huevos.")};
    }
    // Player no recolecta (sin avisar) si no le alcanza la energía.
    if (has_product()) {
        return {};
    }
    // Los animales los ven todos; el inventario y la energía, solo el que
    // recolectó. Player ya gastó la energía: solo se manda el estado nuevo.
    return {to_all(game.get_animals()),
            to_player(id, InventoryUpdatedEvent{game.get_inventory(id)}),
            to_player(id, game.get_status(id))};
}

std::vector<TargetedEvent> ActionHandler::harvest(PlayerId id, Position target) {
    // Se chequea antes: al cosechar, el cultivo sale de la tierra.
    if (!has_empty_slot(game.get_inventory(id))) {
        return {system_notice(id, "Tenés el inventario lleno: no podés cosechar.")};
    }
    const std::optional<HarvestedCrop> crop =
            game.get_farm().harvest_soil_block(target.x, target.y, game.get_generator());
    if (!crop) {
        return {};
    }
    game.add_item(id, Item(harvested_item(crop->type), crop->quality), 1);
    return {to_all(game.get_soil_state(target)),
            to_player(id, InventoryUpdatedEvent{game.get_inventory(id)}),
            spend_action_energy(id, game.get_config().energy.harvest)};
}

TargetedEvent ActionHandler::spend_action_energy(PlayerId id, int cost) {
    game.spend_energy(id, cost);
    return to_player(id, game.get_status(id));
}

std::vector<TargetedEvent> ActionHandler::place_furniture(PlayerId id, uint8_t slot, ItemType type,
                                                          Position target) {
    const Zone& zone = game.get_player_zone(id);
    const ZoneKind kind = zone.get_kind();
    if (kind != ZoneKind::FARM && kind != ZoneKind::CABIN) {
        return {system_notice(id, "Los muebles solo se pueden poner en la granja o en la cabaña.")};
    }
    if (kind == ZoneKind::FARM && !allowed_outside(type)) {
        return {system_notice(id, "La cama va adentro de la cabaña.")};
    }
    const FurnitureSize size = furniture_size(type);
    const ZoneId zone_id = game.get_player_zone_id(id);
    for (int dy = 0; dy < size.height; ++dy) {
        for (int dx = 0; dx < size.width; ++dx) {
            const Position tile{static_cast<int16_t>(target.x + dx),
                                static_cast<int16_t>(target.y + dy)};
            // Encima de un jugador no: lo dejaría encerrado.
            if (game.has_player_at(zone_id, tile)) {
                return {system_notice(id, "No se puede poner un mueble encima de un jugador.")};
            }
            // Cabin no conoce el mapa: las paredes y la salida se chequean acá.
            if (kind == ZoneKind::CABIN &&
                (!zone.can_walk(tile.x, tile.y) || zone.object_at(tile.x, tile.y))) {
                return {system_notice(id, no_room_message(size))};
            }
        }
    }
    const uint8_t quantity_before = game.get_inventory(id).at(slot).quantity;
    try {
        const WorldPosition corner{static_cast<double>(target.x), static_cast<double>(target.y)};
        Player& player = game.get_player(id);
        if (kind == ZoneKind::CABIN) {
            player.place_furniture_in(game.get_farm().get_cabin(), slot, corner, size.width,
                                      size.height);
        } else {
            player.place_furniture_in(game.get_farm(), zone, slot, corner, size.width, size.height);
        }
    } catch (const PlayerAlreadyHasBedError&) {
        return {system_notice(id, "Ya tenés una cama en la cabaña.")};
    } catch (const OccupiedPositionError&) {
        // hay un mueble, un cultivo, un animal o no se camina
        return {system_notice(id, no_room_message(size))};
    } catch (const InvalidPositionError&) {
        return {system_notice(id, "El mueble no entra ahí.")};
    }
    // Player no lo pone (sin avisar) si no le queda energía.
    if (game.get_inventory(id).at(slot).quantity == quantity_before) {
        return {system_notice(id, "Estás demasiado cansado para poner el mueble.")};
    }
    // Player ya gastó la energía: solo se manda el estado nuevo.
    return {to_all(game.get_furniture()),
            to_player(id, InventoryUpdatedEvent{game.get_inventory(id)}),
            to_player(id, game.get_status(id))};
}

std::vector<TargetedEvent> ActionHandler::mine_rock(PlayerId id, Position target) {
    const ZoneId zone = game.get_player_zone_id(id);
    if (zone.kind != ZoneKind::CAVE) {
        return {};  // fuera de la mina, el pico no hace nada
    }
    const int energy_before = game.get_status(id).energy;
    std::optional<MiningResult> result;
    try {
        result = game.get_player(id).mine_rock_in(game.get_mine(), zone.level + 1, target.x,
                                                  target.y, PICKAXE_HIT_MS, game.get_generator());
    } catch (const FullInventoryError&) {
        return {system_notice(id, "Tenés el inventario lleno: no podés llevarte el mineral.")};
    }
    // Player no pica (sin avisar) si no hay roca o no le alcanza la energía:
    // si no gastó energía, el golpe no se dio.
    if (game.get_status(id).energy == energy_before) {
        return {};
    }
    std::vector<TargetedEvent> events{to_player(id, game.get_status(id))};
    if (!result) {
        return events;  // un golpe más, la roca todavía no se rompió
    }
    // La roca se rompió: todos ven que ya no está; el inventario, solo él.
    events.push_back(to_all(game.get_rocks(zone)));
    events.push_back(to_player(id, InventoryUpdatedEvent{game.get_inventory(id)}));
    if (!result->mineral) {
        events.push_back(system_notice(id, "El lapislázuli se rompió al picarlo."));
    }
    // Al sacar plata, 10% de probabilidad de spawnear orcos.
    if (result->spawn_orcs && game.spawn_orc_pack(zone, target)) {
        events.push_back(to_all(game.get_enemies(zone)));
        events.push_back(system_notice(id, "¡Se avecina una manada de orcos!"));
    }
    return events;
}

void ActionHandler::register_defeat(PlayerId id, int sala, const EnemyDefeat& muerto) {
    CommunityCenter& centro = game.get_community_center();
    switch (muerto.kind) {
        case EnemyKind::SKELETON:
            centro.register_skeleton_defeat(id, sala);
            break;
        case EnemyKind::ORC:
            centro.register_orc_defeat(id, muerto.group_id, muerto.id);
            break;
        case EnemyKind::VAMPIRE_WOMAN:
        case EnemyKind::VAMPIRE_MAN:
            centro.register_vampire_defeat(id, muerto.group_id, muerto.id);
            break;
        case EnemyKind::SKULL:
            break;  // no se puede matar
    }
}

std::vector<TargetedEvent> ActionHandler::attack(PlayerId id, Position target) {
    const ZoneId zone = game.get_player_zone_id(id);
    if (zone.kind != ZoneKind::CAVE) {
        return {};  // fuera de la mina no hay a quién pegarle
    }
    MineRoom& room = game.get_mine().get_room(zone.level + 1);
    if (!room.has_living_enemy_at(target.x, target.y)) {
        return {};  // pegarle al aire no cansa
    }
    const WorldPosition center{target.x + 0.5, target.y + 0.5};
    // Player gasta la energía; devuelve 0 si no pudo (cooldown, lejos o cansado).
    const int damage = game.get_player(id).attack(center);
    if (damage == 0) {
        return {};
    }
    const std::optional<EnemyDefeat> defeat =
            room.strike_enemy_at(target.x, target.y, damage, game.get_generator());
    if (defeat) {
        // Para el set de pelea del centro comunitario: quién lo mató y dónde.
        register_defeat(id, zone.level + 1, *defeat);
    }
    // Todos ven cómo quedó el enemigo; la energía, solo él.
    std::vector<TargetedEvent> events{to_all(game.get_enemies(zone)),
                                      to_player(id, game.get_status(id))};
    if (defeat) {
        events.push_back(to_all(game.get_loot(zone)));  // murió: soltó su loot
    }
    return events;
}

std::vector<TargetedEvent> ActionHandler::open_mine_chest(PlayerId id, Position target) {
    const ZoneId zone = game.get_player_zone_id(id);
    MineRoom& room = game.get_mine().get_room(zone.level + 1);
    const std::optional<int> index = room.chest_index_at(target.x, target.y);
    if (!index) {
        return {};
    }
    MineChest& chest = room.get_chest(*index);
    if (chest.was_opened()) {
        return {system_notice(id, "El cofre está vacío.")};
    }
    const uint32_t gold_before = game.get_status(id).gold;
    game.get_player(id).open_mine_chest(chest);
    const uint32_t found = game.get_status(id).gold - gold_before;
    // Todos ven que quedó abierto; el oro, solo él.
    return {to_all(game.get_mine_chests(zone)), to_player(id, game.get_status(id)),
            system_notice(id, "Encontraste " + std::to_string(found) + " de oro en el cofre.")};
}

MoveOutcome ActionHandler::move(const PlayerId id, const MoveCommand& command) {
    MoveOutcome outcome;
    Player& player = game.get_player(id);
    if (!player.can_step()) {
        return outcome;  // BLOCKED
    }
    outcome.result = game.move_player(id, command.dir);
    if (outcome.result == MoveResult::BLOCKED) {
        return outcome;
    }
    player.take_step();
    if (outcome.result == MoveResult::CHANGED_ZONE) {
        return outcome;  // Llegó por una salida: no hay loot en la llegada.
    }
    const ZoneId zone = game.get_player_zone_id(id);
    // a todos: la nueva posición.
    outcome.events.push_back(to_all(PlayerMovedEvent{id, game.get_player_position(id), zone}));
    // Si pisó loot, lo junta: todos ven que ya no está; el inventario y el oro, solo él.
    if (game.collect_loot(id)) {
        outcome.events.push_back(to_all(game.get_loot(zone)));
        outcome.events.push_back(to_player(id, InventoryUpdatedEvent{game.get_inventory(id)}));
        outcome.events.push_back(to_player(id, game.get_status(id)));
    }
    return outcome;
}
