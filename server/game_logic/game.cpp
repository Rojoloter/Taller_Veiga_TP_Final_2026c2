#include "game.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <optional>
#include <utility>
#include <vector>

#include "../../common/game/crop_type.h"
#include "../server_error.h"

GameSaveData Game::get_save_data() const {
    GameSaveData data{.game_name = game_name,
                      .map = map,
                      .config = config,
                      .day = day_cycle.get_day(),
                      .next_mine_group_id = mine.get_next_group_id(),
                      .players = {},
                      .farm = farm.get_save_data(),
                      .community_center = community_center.get_save_data()};

    data.config.max_players = max_players;

    for (const auto& pair: players) {
        data.players.push_back(pair.second.get_save_data());
    }
    for (const auto& pair: disconnected_players) {
        data.players.push_back(pair.second.get_save_data());
    }
    return data;
}

namespace {


// Las posiciones del mundo están en baldosas: (3.5, 7.5) es el centro de la
// baldosa (3, 7).
WorldPosition to_world(Position tile) { return {tile.x + 0.5, tile.y + 0.5}; }

Position to_tile(WorldPosition pos) {
    return {static_cast<int16_t>(std::floor(pos.x)), static_cast<int16_t>(std::floor(pos.y))};
}
// La calidad de un objeto, como viaja al cliente.
ItemQuality to_item_quality(const std::optional<CropQuality>& quality) {
    if (!quality) {
        return ItemQuality::NONE;
    }
    switch (*quality) {
        case CropQuality::BASE:
            return ItemQuality::BASE;
        case CropQuality::GOOD:
            return ItemQuality::GOOD;
        case CropQuality::EXCELLENT:
            return ItemQuality::EXCELLENT;
        case CropQuality::INCREDIBLE:
            return ItemQuality::INCREDIBLE;
        case CropQuality::PERFECT:
            return ItemQuality::PERFECT;
    }
    return ItemQuality::NONE;
}

// La baldosa vecina en esa dirección.
Position step(Position tile, Direction direction) {
    switch (direction) {
        case Direction::UP:
            --tile.y;
            break;
        case Direction::DOWN:
            ++tile.y;
            break;
        case Direction::LEFT:
            --tile.x;
            break;
        case Direction::RIGHT:
            ++tile.x;
            break;
    }
    return tile;
}

// El tipo de enemigo, como viaja al cliente.
EnemyType to_enemy_type(const EnemyKind kind) {
    switch (kind) {
        case EnemyKind::SKELETON:
            return EnemyType::SKELETON;
        case EnemyKind::ORC:
            return EnemyType::ORC;
        case EnemyKind::VAMPIRE_WOMAN:
            return EnemyType::VAMPIRE_WOMAN;
        case EnemyKind::VAMPIRE_MAN:
            return EnemyType::VAMPIRE_MAN;
        case EnemyKind::SKULL:
            return EnemyType::SKULL;
    }
    return EnemyType::SKELETON;
}

// Si las dos listas de llamas se ven igual en el cliente (mismas baldosas y colores).
bool same_flames(const FlamesEvent& a, const FlamesEvent& b) {
    return std::equal(a.flames.begin(), a.flames.end(), b.flames.begin(), b.flames.end(),
                      [](const FlameInfo& x, const FlameInfo& y) {
                          return x.pos.x == y.pos.x && x.pos.y == y.pos.y && x.color == y.color;
                      });
}

bool same_blood(const BloodEvent& a, const BloodEvent& b) {
    return a.stains.size() == b.stains.size() &&
           std::equal(
                   a.stains.begin(), a.stains.end(), b.stains.begin(),
                   [](const Position& p, const Position& q) { return p.x == q.x && p.y == q.y; });
}

// Si con ese golpe cae sangre: el jugador quedó gravemente herido o murió.
// Gravemente herido es lo mismo que herido (Player::is_wounded).
bool bled(const int health_before, const int health_after, const int max_health) {
    const double badly_hurt = max_health * Player::WOUNDED_HEALTH_RATIO;
    const bool became_badly_hurt = health_before > badly_hurt && health_after <= badly_hurt;
    const bool died = health_before > 0 && health_after == 0;
    return became_badly_hurt || died;
}


}  // namespace

const DonationSet Game::CROPS_SET({{ItemType::STRAWBERRY, 3},
                                   {ItemType::GREEN_ONION, 3},
                                   {ItemType::POTATO, 3},
                                   {ItemType::PUMPKIN, 3}},
                                  CropQuality::INCREDIBLE);

const DonationSet Game::MINERALS_SET({{ItemType::COAL, 10},
                                      {ItemType::LAPIS_LAZULI, 7},
                                      {ItemType::SILVER, 5},
                                      {ItemType::GOLD, 3}});

const DonationSet Game::ANIMAL_PRODUCTS_SET({{ItemType::MILK, 5}, {ItemType::EGG, 10}});

Game::Game(const std::string& game_name, uint8_t max_players, Map game_map,
           const GameConfig& config):
        game_name(game_name),
        max_players(max_players),
        map(std::move(game_map)),
        farm(map.farm.get_width(), map.farm.get_height(), CABIN_INTERIOR_WIDTH,
             CABIN_INTERIOR_HEIGHT),
        mine(config.cave()),
        generator(std::random_device{}()),
        config(config),
        day_cycle(config.ms_per_minute),
        community_center(CROPS_SET, MINERALS_SET, ANIMAL_PRODUCTS_SET) {
    farm.set_pasture(pasture());
    farm.set_animal_limits(config.max_cows, config.max_chickens);
    // Una sala por nivel de la caverna. Las trampas van una sola vez.
    // Rocas y enemigos aparecen al entrar (populate_level).
    for (size_t i = 0; i < map.cave.size(); ++i) {
        const Zone& nivel = map.cave[i];
        mine.add_room(nivel.get_width(), nivel.get_height());
        mine.place_traps(static_cast<int>(i) + 1, nivel);
    }
}

Game::Game(const GameSaveData& data):
        game_name(data.game_name),
        max_players(data.config.max_players),
        map(data.map),
        farm(data.farm, map.farm),
        mine(data.config.cave(), data.next_mine_group_id),
        generator(std::random_device{}()),
        config(data.config),
        day_cycle(config.ms_per_minute, data.day),
        community_center(data.community_center) {
    if (max_players == 0) {
        throw InvalidQuantityError();
    }
    if (data.players.size() > max_players) {
        throw GameFullError();
    }

    for (const auto& saved_player: data.players) {
        if (disconnected_players.count(saved_player.id) > 0) {
            throw ClientAlreadyInGameError();
        }

        disconnected_players.try_emplace(saved_player.id, saved_player);
    }

    for (size_t i = 0; i < map.cave.size(); ++i) {
        const Zone& room = map.cave[i];
        mine.add_room(room.get_width(), room.get_height());
        mine.place_traps(static_cast<int>(i) + 1, room);
    }
}

std::vector<Position> Game::pasture() const {
    const Zone& zona = map.farm;
    const Position puerta = spawn_position();
    std::vector<Position> baldosas;
    for (int16_t y = 0; y < zona.get_height(); ++y) {
        for (int16_t x = 0; x < zona.get_width(); ++x) {
            const bool es_la_puerta = x == puerta.x && y == puerta.y;
            if (zona.can_walk(x, y) && !zona.object_at(x, y) && !es_la_puerta) {
                baldosas.push_back({x, y});
            }
        }
    }
    auto distancia = [puerta](Position baldosa) {
        const int dx = baldosa.x - puerta.x;
        const int dy = baldosa.y - puerta.y;
        return dx * dx + dy * dy;
    };
    // stable_sort: a igual distancia, el orden de recorrido (el resultado es siempre el mismo).
    std::stable_sort(baldosas.begin(), baldosas.end(),
                     [&](Position a, Position b) { return distancia(a) < distancia(b); });
    return baldosas;
}

AnimalsEvent Game::get_animals() const {
    AnimalsEvent evento;
    for (const Cow& vaca: farm.get_cows()) {
        evento.animals.push_back(
                {vaca.get_id(), AnimalKind::COW, vaca.get_position(), vaca.is_ready_to_milk()});
    }
    for (const Chicken& gallina: farm.get_chickens()) {
        evento.animals.push_back({gallina.get_id(), AnimalKind::CHICKEN, gallina.get_position(),
                                  gallina.get_available_eggs() > 0});
    }
    return evento;
}

Position Game::spawn_position() const {
    const Zone& zone = map.farm;
    // Frente a la puerta de la cabaña, si se puede pisar.
    if (const std::optional<Position> door = cabin_door()) {
        const Position front{door->x, static_cast<int16_t>(door->y + 1)};
        if (zone.can_walk(front.x, front.y)) {
            return front;
        }
    }
    // La puerta da al borde o a algo que no se camina: la primera baldosa libre.
    for (int16_t y = 0; y < zone.get_height(); ++y) {
        for (int16_t x = 0; x < zone.get_width(); ++x) {
            if (zone.can_walk(x, y)) {
                return {x, y};
            }
        }
    }
    throw InvalidPositionError();
}

std::optional<Position> Game::cabin_door() const {
    const std::optional<MapObject> cabin = map.farm.find_object(ObjectType::CABIN);
    if (!cabin) {
        return std::nullopt;
    }
    const ObjectSize size = object_size(ObjectType::CABIN);
    return Position{static_cast<int16_t>(cabin->x + CABIN_DOOR_COLUMN),
                    static_cast<int16_t>(cabin->y + size.height - 1)};
}

Position Game::cabin_entrance() const {
    const std::optional<MapObject> exit = map.cabin.find_object(ObjectType::CABIN_EXIT);
    return {exit->x, static_cast<int16_t>(exit->y - 1)};
}

Position Game::add_player(PlayerId player_id) {
    if (players.count(player_id) > 0) {
        throw ClientAlreadyInGameError();
    }
    if (players.size() >= max_players) {
        throw GameFullError();
    }
    const auto disconnected = disconnected_players.find(player_id);
    if (disconnected != disconnected_players.end()) {
        players.emplace(player_id, std::move(disconnected->second));
        disconnected_players.erase(disconnected);
        const auto [zone, tile] = wake_up_place(player_id);
        players.at(player_id).teleport(zone, to_world(tile));
        return tile;
    }
    if (players.size() + disconnected_players.size() >= max_players) {
        throw GameFullError();
    }
    const Position spawn = spawn_position();
    std::uniform_int_distribution<int> initial_gold(0, config.max_initial_gold);
    players.emplace(player_id, Player(config.player, player_id, to_world(spawn),
                                      ZoneId{ZoneKind::FARM}, initial_gold(generator)));
    return spawn;
}

std::vector<ServerMessage> Game::remove_player(PlayerId player_id) {
    const auto player = players.find(player_id);
    if (player != players.end()) {
        disconnected_players.emplace(player_id, std::move(player->second));
        players.erase(player);
    }
    if (day_cycle.on_player_left(player_id)) {
        return start_day();
    }
    return {};
}

std::vector<ServerMessage> Game::tick(int64_t dt_ms) {
    // El tiempo baja el cooldown de ataque de cada jugador.
    for (auto& [id, player]: players) {
        player.add_time(static_cast<int>(dt_ms));
    }
    const DayTick tick_dia = day_cycle.tick(dt_ms, players);
    std::vector<ServerMessage> eventos;
    if (tick_dia.minutos > 0) {
        eventos.push_back(get_time());
        advance_farm(tick_dia.minutos, eventos);
    }
    if (tick_dia.fin_de_dia) {
        eventos.push_back(*tick_dia.fin_de_dia);
    }
    return eventos;
}

std::vector<ServerMessage> Game::confirm_next_day(PlayerId player_id) {
    if (players.count(player_id) == 0) {
        throw ClientNotInGameError();
    }
    if (!day_cycle.confirm(player_id)) {
        return {};
    }
    return start_day();
}

std::vector<ServerMessage> Game::start_day() {
    community_center.reset_combat_visits();
    for (auto& [id, player]: players) {
        // Recupera todo solo el que llegó a las 2 am a su cama (sin desmayarse);
        // el resto, la mitad. Todos se despiertan en su cama.
        player.rest(!player.is_unconscious() && is_in_own_bed(id, player));
        const auto [zona, baldosa] = wake_up_place(id);
        player.teleport(zona, to_world(baldosa));
    }
    return {NewDayEvent{day_cycle.get_day()}};
}

bool Game::is_in_own_bed(PlayerId player_id, const Player& player) const {
    return player.get_zone().kind == ZoneKind::CABIN &&
           farm.get_cabin().player_bed_contains(player_id, player.get_position());
}

std::pair<ZoneId, Position> Game::wake_up_place(PlayerId player_id) const {
    const auto& camas = farm.get_cabin().get_beds();
    const auto cama = camas.find(player_id);
    if (cama == camas.end()) {
        return {ZoneId{ZoneKind::FARM}, spawn_position()};
    }
    // La baldosa de arriba de la cama (la de la almohada).
    return {ZoneId{ZoneKind::CABIN}, to_tile(cama->second.get_position())};
}

MoveResult Game::move_player(PlayerId player_id, Direction direction) {
    auto player_it = players.find(player_id);
    if (player_it == players.end()) {
        throw ClientNotInGameError();
    }
    Player& player = player_it->second;
    // Al terminar el día (esperando confirmación) o desmayado, no se mueve.
    if (day_cycle.is_waiting_ok() || player.is_unconscious()) {
        return MoveResult::BLOCKED;
    }
    const ZoneId zone_id = player.get_zone();
    const Zone& zone = get_zone(map, zone_id);
    const Position target = step(to_tile(player.get_position()), direction);
    // La puerta es parte de la cabaña (bloquea), pero caminar hacia ella es entrar.
    const std::optional<Position> door = cabin_door();
    if (zone_id.kind == ZoneKind::FARM && door && door->x == target.x && door->y == target.y) {
        player.teleport(ZoneId{ZoneKind::CABIN}, to_world(cabin_entrance()));
        return MoveResult::CHANGED_ZONE;
    }
    if (!zone.can_walk(target.x, target.y)) {
        return MoveResult::BLOCKED;
    }
    // Los muebles de la granja no están en el mapa: se chequean aparte.
    if (zone_id.kind == ZoneKind::FARM && farm.blocks_movement_at(target.x, target.y)) {
        return MoveResult::BLOCKED;
    }
    if (zone_id.kind == ZoneKind::CABIN &&
        farm.get_cabin().blocks_movement_at(target.x, target.y)) {
        return MoveResult::BLOCKED;
    }
    // TODO: movimiento continuo (Player::move con la velocidad y el tiempo)
    // cuando el protocolo mande posiciones continuas. Por ahora, una baldosa
    // por comando.
    player.teleport(zone_id, to_world(target));
    const std::optional<MapObject> object = zone.object_at(target.x, target.y);
    if (!object) {
        return MoveResult::MOVED;
    }
    // Salir de la cabaña: aparece frente a la puerta.
    if (object->type == ObjectType::CABIN_EXIT) {
        player.teleport(ZoneId{ZoneKind::FARM}, to_world(spawn_position()));
        return MoveResult::CHANGED_ZONE;
    }
    return take_exit(player_id, object->type);
}

MoveResult Game::take_exit(PlayerId player_id, ObjectType tipo) {
    Player& player = get_player(player_id);
    const std::optional<ExitDestination> exit = exit_destination(tipo, player.get_zone());
    if (!exit) {
        return MoveResult::MOVED;
    }
    // El mapa está validado: la salida de destino siempre existe.
    const std::optional<MapObject> arrival = get_zone(map, exit->zone).find_object(exit->arrival);
    if (!arrival) {
        return MoveResult::MOVED;
    }
    player.teleport(exit->zone, to_world(Position{arrival->x, arrival->y}));
    // El primero en entrar a un nivel vacío lo encuentra repoblado
    if (exit->zone.kind == ZoneKind::CAVE && is_alone_in(exit->zone, player_id)) {
        mine.populate_level(exit->zone.level + 1, get_zone(map, exit->zone), generator);
    }
    return MoveResult::CHANGED_ZONE;
}

bool Game::descend_cave(PlayerId player_id) {
    const bool en_la_mina = get_player_zone_id(player_id).kind == ZoneKind::CAVE;
    const ObjectType salida = en_la_mina ? ObjectType::STAIRS : ObjectType::MINE_ENTRANCE;
    return take_exit(player_id, salida) == MoveResult::CHANGED_ZONE;
}

Player& Game::get_player(PlayerId player_id) {
    const auto it = players.find(player_id);
    if (it == players.end()) {
        throw ClientNotInGameError();
    }
    return it->second;
}

const Zone& Game::get_player_zone(PlayerId player_id) const {
    auto it = players.find(player_id);
    if (it == players.end()) {
        throw ClientNotInGameError();
    }
    return get_zone(map, it->second.get_zone());
}

ZoneId Game::get_player_zone_id(PlayerId player_id) const {
    auto it = players.find(player_id);
    if (it == players.end()) {
        throw ClientNotInGameError();
    }
    return it->second.get_zone();
}
TimeUpdatedEvent Game::get_time() const {
    return TimeUpdatedEvent{static_cast<uint16_t>(day_cycle.get_day()),
                            static_cast<uint16_t>(day_cycle.get_minute_of_day())};
}

Inventory Game::get_inventory(PlayerId player_id) const {
    const auto player_it = players.find(player_id);
    if (player_it == players.end()) {
        throw ClientNotInGameError();
    }
    const ItemInventory& items = player_it->second.get_inventory();
    Inventory slots{};
    for (int i = 0; i < items.get_capacity() && i < static_cast<int>(slots.size()); ++i) {
        slots[i] = to_inventory_slot(items.get_slot(i));
    }
    return slots;
}

InventorySlot to_inventory_slot(const std::optional<ItemStack>& stack) {
    if (!stack) {
        return InventorySlot{};
    }
    return InventorySlot{stack->item.get_type(), static_cast<uint8_t>(stack->quantity),
                         to_item_quality(stack->item.get_quality())};
}
std::map<PlayerId, Position> Game::get_players_positions() const {
    std::map<PlayerId, Position> positions;
    for (const auto& pair: players) {
        positions.emplace(pair.first, to_tile(pair.second.get_position()));
    }
    return positions;
}

bool Game::can_act(PlayerId player_id) const {
    const auto it = players.find(player_id);
    if (it == players.end()) {
        throw ClientNotInGameError();
    }
    return !day_cycle.is_waiting_ok() && !it->second.is_unconscious();
}

PlayerCondition Game::get_player_condition(PlayerId player_id) const {
    const auto it = players.find(player_id);
    if (it == players.end()) {
        throw ClientNotInGameError();
    }
    if (it->second.is_unconscious()) {
        return PlayerCondition::UNCONSCIOUS;
    }
    return it->second.is_exhausted() ? PlayerCondition::EXHAUSTED : PlayerCondition::AWAKE;
}

Position Game::get_player_position(PlayerId player_id) const {
    const auto it = players.find(player_id);
    if (it == players.end()) {
        throw ClientNotInGameError();
    }
    return to_tile(it->second.get_position());
}

void Game::remove_item(PlayerId player_id, int slot, int quantity) {
    const auto it = players.find(player_id);
    if (it == players.end()) {
        throw ClientNotInGameError();
    }
    it->second.get_inventory().remove_item(slot, quantity);
}

void Game::add_item(PlayerId player_id, const Item& item, int quantity) {
    const auto it = players.find(player_id);
    if (it == players.end()) {
        throw ClientNotInGameError();
    }
    it->second.get_inventory().add_item(item, quantity);
}

SoilUpdatedEvent Game::get_soil_state(Position tile) const {
    const std::optional<CropType> crop = farm.get_crop_type(tile.x, tile.y);
    return SoilUpdatedEvent{tile,
                            farm.is_soil_treated(tile.x, tile.y),
                            crop.has_value(),
                            farm.needs_watering(tile.x, tile.y),
                            farm.is_ready_to_harvest(tile.x, tile.y),
                            crop.value_or(CropType::STRAWBERRY)};
}

void Game::advance_farm(int minutes, std::vector<ServerMessage>& eventos) {
    // Solo las baldosas con cultivo cambian con el tiempo.
    std::vector<SoilUpdatedEvent> antes;
    for (int16_t y = 0; y < farm.get_height(); ++y) {
        for (int16_t x = 0; x < farm.get_width(); ++x) {
            if (farm.has_crop(x, y)) {
                antes.push_back(get_soil_state({x, y}));
            }
        }
    }
    const AnimalsEvent animales_antes = get_animals();
    farm.add_time(minutes);
    // Una vaca quedó lista para ordeñar o una gallina puso huevos: se avisa a todos.
    const AnimalsEvent animales_ahora = get_animals();
    for (size_t i = 0; i < animales_ahora.animals.size(); ++i) {
        if (animales_ahora.animals[i].has_product != animales_antes.animals[i].has_product) {
            eventos.push_back(animales_ahora);
            break;
        }
    }
    for (const SoilUpdatedEvent& previo: antes) {
        const SoilUpdatedEvent ahora = get_soil_state(previo.pos);
        if (ahora.needs_watering != previo.needs_watering || ahora.ready != previo.ready) {
            eventos.push_back(ahora);
        }
    }
}

void Game::spend_energy(PlayerId player_id, int amount) {
    const auto it = players.find(player_id);
    if (it == players.end()) {
        throw ClientNotInGameError();
    }
    it->second.spend_action_energy(amount);  // Herido, el doble.
}

PlayerStatusEvent Game::get_status(PlayerId player_id) const {
    const auto it = players.find(player_id);
    if (it == players.end()) {
        throw ClientNotInGameError();
    }
    const Player& player = it->second;
    return PlayerStatusEvent{static_cast<uint16_t>(player.get_health()),
                             static_cast<uint16_t>(player.get_max_health()),
                             static_cast<uint16_t>(player.get_energy()),
                             static_cast<uint16_t>(player.get_max_energy()),
                             static_cast<uint32_t>(player.get_gold_coins())};
}

FurnitureEvent Game::get_furniture() const {
    FurnitureEvent event;
    const auto add = [&event](ItemType type, const Furniture& mueble, ZoneKind zone) {
        event.furniture.push_back({type, to_tile(mueble.get_position()), zone});
    };
    for (const Chest& chest: farm.get_chests()) {
        add(ItemType::CHEST, chest, ZoneKind::FARM);
    }
    for (const Decoration& deco: farm.get_decorations()) {
        add(deco.get_type(), deco, ZoneKind::FARM);
    }
    const Cabin& cabin = farm.get_cabin();
    for (const auto& [owner, bed]: cabin.get_beds()) {
        add(ItemType::BED, bed, ZoneKind::CABIN);
    }
    for (const Chest& chest: cabin.get_chests()) {
        add(ItemType::CHEST, chest, ZoneKind::CABIN);
    }
    for (const Decoration& deco: cabin.get_decorations()) {
        add(deco.get_type(), deco, ZoneKind::CABIN);
    }
    return event;
}

bool Game::has_player_at(ZoneId zone, Position tile) const {
    return std::any_of(players.begin(), players.end(), [zone, tile](const auto& par) {
        const Position pos = to_tile(par.second.get_position());
        return par.second.get_zone() == zone && pos.x == tile.x && pos.y == tile.y;
    });
}

bool Game::is_alone_in(const ZoneId zone, const PlayerId player_id) const {
    return std::none_of(players.begin(), players.end(), [zone, player_id](const auto& par) {
        return par.first != player_id && par.second.get_zone() == zone;
    });
}

RocksEvent Game::get_rocks(const ZoneId zone) const {
    RocksEvent event{zone.level, {}};
    // ZoneId cuenta los niveles desde 0; Mine, desde 1.
    for (const RockTile& rock: mine.get_room(zone.level + 1).get_rocks()) {
        event.rocks.push_back(
                {Position{static_cast<int16_t>(rock.x), static_cast<int16_t>(rock.y)}, rock.type});
    }
    return event;
}

EnemiesEvent Game::get_enemies(const ZoneId zone) const {
    EnemiesEvent event{zone.level, {}};
    for (const EnemySpot& enemy: mine.get_room(zone.level + 1).get_enemies()) {
        event.enemies.push_back({static_cast<uint16_t>(enemy.id), to_enemy_type(enemy.kind),
                                 to_tile(enemy.position), enemy.alive,
                                 static_cast<uint16_t>(std::max(0, enemy.health)),
                                 static_cast<uint16_t>(std::max(0, enemy.max_health)),
                                 enemy.attacking});
    }
    return event;
}

LootEvent Game::get_loot(const ZoneId zone) const {
    LootEvent event{zone.level, {}};
    // ZoneId cuenta los niveles desde 0; Mine, desde 1.
    for (const LootDrop& drop: mine.get_room(zone.level + 1).get_loot_drops()) {
        event.drops.push_back(to_tile(drop.get_position()));
    }
    return event;
}

bool Game::collect_loot(const PlayerId id) {
    const ZoneId zone = get_player_zone_id(id);
    if (zone.kind != ZoneKind::CAVE) {
        return false;
    }
    const Position tile = get_player_position(id);
    return mine.get_room(zone.level + 1).collect_loot_at(tile.x, tile.y, get_player(id));
}

CommunityCenter& Game::get_community_center() { return community_center; }

bool Game::has_market_bonus() const {
    return community_center.has_market_bonus(day_cycle.get_day());
}

MineUpdate Game::tick_mine(const int64_t dt_ms) {
    MineUpdate update;
    if (day_cycle.is_waiting_ok()) {
        return update;
    }
    // Los jugadores despiertos de cada nivel; los niveles sin nadie no avanzan.
    std::map<uint8_t, std::vector<Player*>> in_level;
    for (auto& [id, player]: players) {
        const ZoneId zone = player.get_zone();
        if (zone.kind == ZoneKind::CAVE) {
            in_level[zone.level].push_back(&player);
        }
    }
    for (const auto& [level, level_players]: in_level) {
        const ZoneId zone{ZoneKind::CAVE, level};
        const Zone& room_map = get_zone(map, zone);
        // ZoneId cuenta los niveles desde 0; Mine, desde 1.
        MineRoom& room = mine.get_room(level + 1);

        // Solo los despiertos son blanco de enemigos, llamas y trampas.
        std::vector<Player*> awake;
        std::vector<RoomTarget> targets;
        std::map<PlayerId, int> health_before;
        for (Player* player: level_players) {
            health_before[player->get_id()] = player->get_health();
            if (!player->is_unconscious()) {
                awake.push_back(player);
                targets.push_back({player->get_id(), player->get_position()});
            }
        }
        const FlamesEvent flames_before = get_flames(zone);
        const BloodEvent blood_before = get_blood(zone);
        room.tick_blood(static_cast<int>(dt_ms));  // se secan las manchas viejas

        // Los enemigos (y los disparos de la calavera), y después las trampas y las llamas.
        const RoomTickResult result = room.tick(static_cast<int>(dt_ms), targets, room_map);
        std::set<PlayerId> hurt = room.tick_hazards(static_cast<int>(dt_ms), awake, room_map);
        for (const EnemyHit& hit: result.hits) {
            players.at(hit.player).receive_damage(hit.damage);
            hurt.insert(hit.player);
        }
        for (const PlayerId id: hurt) {
            // Para el set de pelea: recibió daño en esta sala.
            community_center.register_enemy_damage(id);
            update.hurt_players.insert(id);
        }

        // La sangre: si alguno quedó gravemente herido o murió, los vampiros
        // muertos de al lado reviven en unos segundos.
        for (const Player* player: level_players) {
            if (bled(health_before[player->get_id()], player->get_health(),
                     player->get_max_health())) {
                room.notify_blood(player->get_position());
            }
        }

        if (result.changed) {
            update.events.push_back(get_enemies(zone));
        }
        const FlamesEvent flames_after = get_flames(zone);
        if (!same_flames(flames_before, flames_after)) {
            update.events.push_back(flames_after);
        }
        const BloodEvent blood_after = get_blood(zone);
        if (!same_blood(blood_before, blood_after)) {
            update.events.push_back(blood_after);
        }
    }
    return update;
}

FlamesEvent Game::get_flames(const ZoneId zone) const {
    FlamesEvent event{zone.level, {}};
    for (const Flame& flame: mine.get_room(zone.level + 1).get_flames()) {
        const FlameColor color =
                flame.get_type() == FlameType::GREEN ? FlameColor::GREEN : FlameColor::BLUE;
        event.flames.push_back({to_tile(flame.get_position()), color});
    }
    return event;
}

bool Game::spawn_orc_pack(const ZoneId zone, const Position near) {
    // Las baldosas de los jugadores de ese nivel: ahí no puede aparecer un orco.
    std::set<std::pair<int, int>> taken;
    for (const auto& [id, player]: players) {
        if (player.get_zone() == zone) {
            const Position tile = to_tile(player.get_position());
            taken.insert({tile.x, tile.y});
        }
    }
    return mine.spawn_orc_pack(zone.level + 1, get_zone(map, zone), near.x, near.y, generator,
                               std::move(taken));
}

MineChestsEvent Game::get_mine_chests(const ZoneId zone) const {
    MineChestsEvent event{zone.level, {}};
    for (const MineChest& chest: mine.get_room(zone.level + 1).get_chests()) {
        event.chests.push_back({to_tile(chest.get_position()), chest.was_opened()});
    }
    return event;
}

BloodEvent Game::get_blood(const ZoneId zone) const {
    BloodEvent event{zone.level, {}};
    for (const BloodStain& stain: mine.get_room(zone.level + 1).get_blood_stains()) {
        event.stains.push_back(to_tile(stain.position));
    }
    return event;
}
