#include "server/handlers/action_handler.h"

#include <algorithm>
#include <numeric>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "common/game/crop_type.h"
#include "common/map/map.h"
#include "common/messages/mine_events.h"
#include "common/messages/player_events.h"
#include "common/messages/types.h"
#include "common/messages/world_events.h"
#include "server/config/game_config.h"
#include "server/game_logic/enemies/skeleton.h"
#include "server/game_logic/inventory/item.h"
#include "tests/test_maps.h"

namespace {

// Inventario inicial: herramientas en los slots 0 a 3 y la cama en el 4; el resto, vacío.
constexpr uint8_t PICKAXE_SLOT = 0;
constexpr uint8_t WATERING_CAN_SLOT = 1;
constexpr uint8_t SHOVEL_SLOT = 2;
constexpr uint8_t SWORD_SLOT = 3;
constexpr uint8_t BED_SLOT = 4;
constexpr uint8_t SEEDS_SLOT = 5;  // primer slot libre

struct TwoPlayerGame {
    Game game{"test", 2, test_map()};
    Market market{game};
    ActionHandler actions{game, market};
    TwoPlayerGame() { game.add_player(1); }
};

struct OnePlayerGame {
    Game game{"test", 1, test_map()};
    Market market{game};
    ActionHandler actions{game, market};
    OnePlayerGame() { game.add_player(1); }
};

// Le da semillas al jugador (caen en SEEDS_SLOT).
void give_seeds(Game& game, PlayerId id, ItemType seed, int quantity) {
    game.add_item(id, Item(seed), quantity);
}

// Pasa el tiempo de la granja hasta que el cultivo de la baldosa esté listo
// (con un tope, para que el test no quede colgado si nunca lo está).
void grow_until_ready(Farm& farm, Position tile) {
    for (int i = 0; i < 2000 && !farm.is_ready_to_harvest(tile.x, tile.y); ++i) {
        farm.add_time(60);
    }
}

// Ara, planta una papa en la baldosa y la hace crecer hasta que esté lista.
void plant_ripe_potato(OnePlayerGame& g, Position tile) {
    give_seeds(g.game, 1, ItemType::POTATO_SEED, 1);
    g.actions.use_item(1, {SHOVEL_SLOT, tile});
    g.actions.use_item(1, {SEEDS_SLOT, tile});
    grow_until_ready(g.game.get_farm(), tile);
}

}  // namespace

// --- Arar ---

TEST(ActionHandlerTest, ShovelTillsGrassNextToThePlayer) {
    OnePlayerGame g;
    const Position target{SPAWN_X + 1, SPAWN_Y};

    const std::vector<TargetedEvent> events = g.actions.use_item(1, {SHOVEL_SLOT, target});

    ASSERT_EQ(events.size(), 2u);                   // la tierra y la energía
    EXPECT_FALSE(events[0].recipient.has_value());  // la tierra la ven todos
    const auto* soil = std::get_if<SoilUpdatedEvent>(&events[0].event);
    ASSERT_NE(soil, nullptr);
    EXPECT_EQ(soil->pos.x, target.x);
    EXPECT_TRUE(soil->treated);
    EXPECT_TRUE(g.game.get_farm().is_soil_treated(target.x, target.y));
}

TEST(ActionHandlerTest, CannotTillTwice) {
    OnePlayerGame g;
    const Position target{SPAWN_X + 1, SPAWN_Y};
    g.actions.use_item(1, {SHOVEL_SLOT, target});
    EXPECT_TRUE(g.actions.use_item(1, {SHOVEL_SLOT, target}).empty());
}

TEST(ActionHandlerTest, CannotReachFarTiles) {
    OnePlayerGame g;
    const Position far{SPAWN_X + 2, SPAWN_Y};
    EXPECT_TRUE(g.actions.use_item(1, {SHOVEL_SLOT, far}).empty());
    EXPECT_FALSE(g.game.get_farm().is_soil_treated(far.x, far.y));
}

TEST(ActionHandlerTest, CannotTillUnderObjects) {
    OnePlayerGame g;
    const Position cabin{SPAWN_X, SPAWN_Y - 1};
    EXPECT_TRUE(g.actions.use_item(1, {SHOVEL_SLOT, cabin}).empty());
}

// --- Plantar ---

TEST(ActionHandlerTest, SeedsPlantOnTilledSoil) {
    OnePlayerGame g;
    const Position target{SPAWN_X + 1, SPAWN_Y};
    give_seeds(g.game, 1, ItemType::POTATO_SEED, 2);
    g.actions.use_item(1, {SHOVEL_SLOT, target});

    const std::vector<TargetedEvent> events = g.actions.use_item(1, {SEEDS_SLOT, target});

    ASSERT_EQ(events.size(), 3u);                   // la tierra, el inventario y la energía
    EXPECT_FALSE(events[0].recipient.has_value());  // la tierra la ven todos
    const auto* soil = std::get_if<SoilUpdatedEvent>(&events[0].event);
    ASSERT_NE(soil, nullptr);
    EXPECT_TRUE(soil->has_crop);
    EXPECT_EQ(soil->crop, CropType::POTATO);
    // El inventario nuevo le llega solo al que plantó, con una semilla menos.
    EXPECT_EQ(events[1].recipient, std::optional<PlayerId>(1));
    EXPECT_NE(std::get_if<InventoryUpdatedEvent>(&events[1].event), nullptr);
    EXPECT_EQ(g.game.get_inventory(1)[SEEDS_SLOT].quantity, 1);
}

TEST(ActionHandlerTest, CannotPlantOnUntilledSoil) {
    OnePlayerGame g;
    give_seeds(g.game, 1, ItemType::POTATO_SEED, 1);
    EXPECT_TRUE(g.actions.use_item(1, {SEEDS_SLOT, {SPAWN_X + 1, SPAWN_Y}}).empty());
    EXPECT_EQ(g.game.get_inventory(1)[SEEDS_SLOT].quantity, 1);  // no gastó la semilla
}

TEST(ActionHandlerTest, CannotPlantTwiceOnTheSameTile) {
    OnePlayerGame g;
    const Position target{SPAWN_X + 1, SPAWN_Y};
    give_seeds(g.game, 1, ItemType::POTATO_SEED, 2);
    g.actions.use_item(1, {SHOVEL_SLOT, target});
    g.actions.use_item(1, {SEEDS_SLOT, target});
    EXPECT_TRUE(g.actions.use_item(1, {SEEDS_SLOT, target}).empty());
    EXPECT_EQ(g.game.get_inventory(1)[SEEDS_SLOT].quantity, 1);
}

TEST(ActionHandlerTest, UsingTheLastSeedEmptiesTheSlot) {
    OnePlayerGame g;
    const Position target{SPAWN_X + 1, SPAWN_Y};
    give_seeds(g.game, 1, ItemType::PUMPKIN_SEED, 1);
    g.actions.use_item(1, {SHOVEL_SLOT, target});
    g.actions.use_item(1, {SEEDS_SLOT, target});
    EXPECT_EQ(g.game.get_inventory(1)[SEEDS_SLOT].item, ItemType::NONE);
}

// --- Regar ---

TEST(ActionHandlerTest, WateringWithoutCropDoesNothing) {
    OnePlayerGame g;
    const Position target{SPAWN_X + 1, SPAWN_Y};
    g.actions.use_item(1, {SHOVEL_SLOT, target});
    EXPECT_TRUE(g.actions.use_item(1, {WATERING_CAN_SLOT, target}).empty());
}

TEST(ActionHandlerTest, WateringACropUpdatesTheSoil) {
    OnePlayerGame g;
    const Position target{SPAWN_X + 1, SPAWN_Y};
    give_seeds(g.game, 1, ItemType::POTATO_SEED, 1);
    g.actions.use_item(1, {SHOVEL_SLOT, target});
    g.actions.use_item(1, {SEEDS_SLOT, target});

    const std::vector<TargetedEvent> events = g.actions.use_item(1, {WATERING_CAN_SLOT, target});
    ASSERT_EQ(events.size(), 2u);  // la tierra y la energía
    EXPECT_NE(std::get_if<SoilUpdatedEvent>(&events[0].event), nullptr);
}

// --- Cosechar ---

TEST(ActionHandlerTest, HarvestingARipeCropGivesTheProduct) {
    OnePlayerGame g;
    const Position target{SPAWN_X + 1, SPAWN_Y};
    plant_ripe_potato(g, target);
    ASSERT_TRUE(g.game.get_farm().is_ready_to_harvest(target.x, target.y));

    const std::vector<TargetedEvent> events = g.actions.interact(1, {target});

    ASSERT_EQ(events.size(), 3u);                                // tierra, inventario, energía
    EXPECT_FALSE(events[0].recipient.has_value());               // la tierra, a todos
    EXPECT_EQ(events[1].recipient, std::optional<PlayerId>(1));  // el inventario, al que cosechó
    // La semilla se gastó al plantar, así que la papa queda en el mismo slot.
    const InventorySlot slot = g.game.get_inventory(1)[SEEDS_SLOT];
    EXPECT_EQ(slot.item, ItemType::POTATO);
    EXPECT_EQ(slot.quantity, 1);
    EXPECT_NE(slot.quality, ItemQuality::NONE);  // los cultivos tienen calidad
}

TEST(ActionHandlerTest, PotatoIsRemovedAfterHarvest) {
    OnePlayerGame g;
    const Position target{SPAWN_X + 1, SPAWN_Y};
    plant_ripe_potato(g, target);
    g.actions.interact(1, {target});
    EXPECT_FALSE(g.game.get_farm().has_crop(target.x, target.y));
    EXPECT_TRUE(g.game.get_farm().is_soil_treated(target.x, target.y));  // la tierra sigue arada
}

TEST(ActionHandlerTest, CannotHarvestAnUnripeCrop) {
    OnePlayerGame g;
    const Position target{SPAWN_X + 1, SPAWN_Y};
    give_seeds(g.game, 1, ItemType::POTATO_SEED, 1);
    g.actions.use_item(1, {SHOVEL_SLOT, target});
    g.actions.use_item(1, {SEEDS_SLOT, target});
    EXPECT_TRUE(g.actions.interact(1, {target}).empty());
    EXPECT_TRUE(g.game.get_farm().has_crop(target.x, target.y));
}

TEST(ActionHandlerTest, CannotHarvestWithAFullInventory) {
    OnePlayerGame g;
    const Position target{SPAWN_X + 1, SPAWN_Y};
    plant_ripe_potato(g, target);
    g.game.add_item(1, Item(ItemType::COAL), 4 * 50);  // llena los 4 slots libres

    // Le avisa por qué no cosechó (solo a él), y el cultivo no se perdió.
    const std::vector<TargetedEvent> events = g.actions.interact(1, {target});
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events[0].recipient, std::optional<PlayerId>(1));
    EXPECT_NE(std::get<ChatMessageEvent>(events[0].event).text.find("inventario lleno"),
              std::string::npos);
    EXPECT_TRUE(g.game.get_farm().is_ready_to_harvest(target.x, target.y));
}

TEST(ActionHandlerTest, InteractingOnAnEmptyTileDoesNothing) {
    OnePlayerGame g;
    EXPECT_TRUE(g.actions.interact(1, {{SPAWN_X + 1, SPAWN_Y}}).empty());
}

// --- Energía ---

// Herido (20% de vida o menos) rinde la mitad: las acciones cansan el doble.
TEST(ActionHandlerTest, WoundedActionsCostDoubleEnergy) {
    OnePlayerGame g;
    Player& jugador = g.game.get_player(1);
    jugador.set_health(jugador.get_max_health() / 5);
    const uint16_t inicial = g.game.get_status(1).energy;

    g.actions.use_item(1, {SHOVEL_SLOT, {SPAWN_X + 1, SPAWN_Y}});

    EXPECT_EQ(g.game.get_status(1).energy, inicial - 2);
}

// Con un poco más del 20% de vida todavía no está herido.
TEST(ActionHandlerTest, AlmostWoundedActionsCostNormalEnergy) {
    OnePlayerGame g;
    Player& jugador = g.game.get_player(1);
    jugador.set_health(jugador.get_max_health() / 5 + 1);
    const uint16_t inicial = g.game.get_status(1).energy;

    g.actions.use_item(1, {SHOVEL_SLOT, {SPAWN_X + 1, SPAWN_Y}});

    EXPECT_EQ(g.game.get_status(1).energy, inicial - 1);
}

TEST(ActionHandlerTest, EachActionCostsOneEnergy) {
    OnePlayerGame g;
    const uint16_t inicial = g.game.get_status(1).energy;

    const std::vector<TargetedEvent> events =
            g.actions.use_item(1, {SHOVEL_SLOT, {SPAWN_X + 1, SPAWN_Y}});

    EXPECT_EQ(g.game.get_status(1).energy, inicial - 1);
    // El estado nuevo le llega solo al que actuó.
    const auto* status = std::get_if<PlayerStatusEvent>(&events.back().event);
    ASSERT_NE(status, nullptr);
    EXPECT_EQ(events.back().recipient, std::optional<PlayerId>(1));
    EXPECT_EQ(status->energy, inicial - 1);
}

TEST(ActionHandlerTest, WithoutEnergyThePlayerCannotAct) {
    OnePlayerGame g;
    g.game.spend_energy(1, g.game.get_status(1).energy);  // lo deja en 0: se desmaya
    EXPECT_TRUE(g.actions.use_item(1, {SHOVEL_SLOT, {SPAWN_X + 1, SPAWN_Y}}).empty());
}

TEST(ActionHandlerTest, FailedActionsCostNothing) {
    OnePlayerGame g;
    const uint16_t inicial = g.game.get_status(1).energy;
    g.actions.use_item(1, {SHOVEL_SLOT, {SPAWN_X, SPAWN_Y - 1}});  // la cabaña: no se puede
    EXPECT_EQ(g.game.get_status(1).energy, inicial);
}

// --- Snapshot de la granja ---

// Un jugador que entra después recibe la tierra que ya araron los demás.
TEST(ActionHandlerTest, SnapshotHasTheTilledSoil) {
    TwoPlayerGame g;
    const Position arada{SPAWN_X + 1, SPAWN_Y};
    g.actions.use_item(1, {SHOVEL_SLOT, arada});

    g.game.add_player(2);
    const std::vector<TargetedEvent> eventos = g.actions.farm_soil_snapshot(2);

    ASSERT_EQ(eventos.size(), 1u);
    EXPECT_EQ(eventos[0].recipient, std::optional<PlayerId>(2));  // solo al que entra
    const auto* soil = std::get_if<SoilUpdatedEvent>(&eventos[0].event);
    ASSERT_NE(soil, nullptr);
    EXPECT_EQ(soil->pos.x, arada.x);
    EXPECT_EQ(soil->pos.y, arada.y);
    EXPECT_TRUE(soil->treated);
}

TEST(ActionHandlerTest, SnapshotOfAnUntouchedFarmIsEmpty) {
    OnePlayerGame g;
    EXPECT_TRUE(g.actions.farm_soil_snapshot(1).empty());
}

// --- Animales ---

namespace {

// Una vaca (o gallina) al lado del jugador, con su producto listo para recolectar.
Position ready_cow(OnePlayerGame& g) {
    g.game.get_farm().add_cow();
    g.game.get_farm().add_time(2 * 1200);  // Dos días: ya se puede ordeñar.
    return g.game.get_farm().get_cows().at(0).get_position();
}

int count_of(const Inventory& inventario, ItemType objeto) {
    return std::accumulate(inventario.begin(), inventario.end(), 0,
                           [objeto](int total, const InventorySlot& slot) {
                               return slot.item == objeto ? total + slot.quantity : total;
                           });
}

}  // namespace

TEST(ActionHandlerTest, MilkingAReadyCowGivesMilk) {
    OnePlayerGame g;
    const Position vaca = ready_cow(g);

    const std::vector<TargetedEvent> eventos = g.actions.interact(1, {vaca});

    EXPECT_EQ(count_of(g.game.get_inventory(1), ItemType::MILK), 1);
    EXPECT_FALSE(g.game.get_farm().get_cows().at(0).is_ready_to_milk());
    // Todos ven que la vaca ya no tiene leche; el inventario, solo el jugador.
    bool aviso_a_todos = false;
    for (const TargetedEvent& evento: eventos) {
        if (const auto* animales = std::get_if<AnimalsEvent>(&evento.event)) {
            aviso_a_todos = !evento.recipient.has_value();
            EXPECT_FALSE(animales->animals.at(0).has_product);
        }
    }
    EXPECT_TRUE(aviso_a_todos);
}

// Con el inventario lleno no ordeña: le avisa, y la vaca sigue con su leche.
TEST(ActionHandlerTest, CannotMilkWithAFullInventory) {
    OnePlayerGame g;
    const Position vaca = ready_cow(g);
    g.game.add_item(1, Item(ItemType::COAL), 4 * 50);  // llena los 4 slots libres

    const std::vector<TargetedEvent> events = g.actions.interact(1, {vaca});

    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events[0].recipient, std::optional<PlayerId>(1));
    EXPECT_NE(std::get<ChatMessageEvent>(events[0].event).text.find("inventario lleno"),
              std::string::npos);
    EXPECT_TRUE(g.game.get_farm().is_cow_ready_to_milk(0));
    EXPECT_EQ(count_of(g.game.get_inventory(1), ItemType::MILK), 0);
}

TEST(ActionHandlerTest, CowThatIsNotReadyGivesNothing) {
    OnePlayerGame g;
    g.game.get_farm().add_cow();
    const Position vaca = g.game.get_farm().get_cows().at(0).get_position();

    EXPECT_TRUE(g.actions.interact(1, {vaca}).empty());
    EXPECT_EQ(count_of(g.game.get_inventory(1), ItemType::MILK), 0);
}

// Se juntan todos los huevos de una vez.
TEST(ActionHandlerTest, CollectingEggsTakesThemAll) {
    OnePlayerGame g;
    g.game.get_farm().add_chicken();
    g.game.get_farm().add_time(2 * 1200);  // Dos días: dos huevos.
    const Position gallina = g.game.get_farm().get_chickens().at(0).get_position();

    EXPECT_FALSE(g.actions.interact(1, {gallina}).empty());
    EXPECT_EQ(count_of(g.game.get_inventory(1), ItemType::EGG), 2);
    EXPECT_EQ(g.game.get_farm().get_chickens().at(0).get_available_eggs(), 0);
}

// Recolectar gasta 1 de energía, como cosechar (no se descuenta dos veces), y
// al jugador le llega su estado nuevo.
TEST(ActionHandlerTest, MilkingCostsOneEnergy) {
    OnePlayerGame g;
    const Position vaca = ready_cow(g);
    const int antes = g.game.get_status(1).energy;

    const std::vector<TargetedEvent> eventos = g.actions.interact(1, {vaca});

    EXPECT_EQ(g.game.get_status(1).energy, antes - 1);
    const auto* estado = std::get_if<PlayerStatusEvent>(&eventos.back().event);
    ASSERT_NE(estado, nullptr);
    EXPECT_EQ(eventos.back().recipient, std::optional<PlayerId>(1));
    EXPECT_EQ(estado->energy, antes - 1);
}

TEST(ActionHandlerTest, CollectingEggsCostsOneEnergy) {
    OnePlayerGame g;
    g.game.get_farm().add_chicken();
    g.game.get_farm().add_time(1200);  // Un día: un huevo.
    const Position gallina = g.game.get_farm().get_chickens().at(0).get_position();
    const int antes = g.game.get_status(1).energy;

    g.actions.interact(1, {gallina});

    EXPECT_EQ(g.game.get_status(1).energy, antes - 1);
}

// Debajo de un animal no se ara.
TEST(ActionHandlerTest, CannotTillUnderAnAnimal) {
    OnePlayerGame g;
    g.game.get_farm().add_cow();
    const Position vaca = g.game.get_farm().get_cows().at(0).get_position();

    EXPECT_TRUE(g.actions.use_item(1, {SHOVEL_SLOT, vaca}).empty());
    EXPECT_FALSE(g.game.get_farm().is_soil_treated(vaca.x, vaca.y));
}

// --- Muebles ---

// Un mueble que no se pudo poner: solo un aviso del sistema para quien lo intentó.
std::string expect_only_a_notice_to_player_1(const std::vector<TargetedEvent>& events) {
    EXPECT_EQ(events.size(), 1u);
    if (events.size() != 1) {
        return "";
    }
    EXPECT_EQ(events[0].recipient, std::optional<PlayerId>(1));
    const auto* aviso = std::get_if<ChatMessageEvent>(&events[0].event);
    EXPECT_NE(aviso, nullptr);
    if (aviso == nullptr) {
        return "";
    }
    EXPECT_EQ(aviso->kind, ChatKind::SYSTEM);
    return aviso->text;
}

TEST(ActionHandlerTest, PlacingFurnitureShowsItToEveryone) {
    OnePlayerGame g;
    g.game.add_item(1, Item(ItemType::CHAIR), 1);
    const Position tile{SPAWN_X + 1, SPAWN_Y};

    const std::vector<TargetedEvent> events = g.actions.use_item(1, {SEEDS_SLOT, tile});

    ASSERT_FALSE(events.empty());
    EXPECT_FALSE(events[0].recipient.has_value());  // los muebles, a todos
    const auto* muebles = std::get_if<FurnitureEvent>(&events[0].event);
    ASSERT_NE(muebles, nullptr);
    ASSERT_EQ(muebles->furniture.size(), 1u);
    EXPECT_EQ(muebles->furniture[0].type, ItemType::CHAIR);
    EXPECT_EQ(muebles->furniture[0].pos.x, tile.x);
    EXPECT_EQ(muebles->furniture[0].zone, ZoneKind::FARM);
    EXPECT_EQ(g.game.get_inventory(1)[SEEDS_SLOT].item, ItemType::NONE);  // lo usó
}

TEST(ActionHandlerTest, CannotPlaceFurnitureOnAPlayer) {
    OnePlayerGame g;
    g.game.add_item(1, Item(ItemType::CHAIR), 1);
    expect_only_a_notice_to_player_1(g.actions.use_item(1, {SEEDS_SLOT, {SPAWN_X, SPAWN_Y}}));
    EXPECT_EQ(g.game.get_inventory(1)[SEEDS_SLOT].item, ItemType::CHAIR);  // no lo perdió
}

TEST(ActionHandlerTest, CannotPlaceFurnitureOnAnAnimal) {
    OnePlayerGame g;
    const Position tile{SPAWN_X + 1, SPAWN_Y};
    g.game.get_farm().set_pasture({tile});
    g.game.get_farm().add_cow();
    g.game.add_item(1, Item(ItemType::CHAIR), 1);
    expect_only_a_notice_to_player_1(g.actions.use_item(1, {SEEDS_SLOT, tile}));
}

TEST(ActionHandlerTest, AnimalsDoNotAppearOnFurniture) {
    OnePlayerGame g;
    const Position chair{SPAWN_X + 1, SPAWN_Y};
    const Position free{SPAWN_X + 2, SPAWN_Y};
    g.game.get_farm().set_pasture({chair, free});
    g.game.add_item(1, Item(ItemType::CHAIR), 1);
    g.actions.use_item(1, {SEEDS_SLOT, chair});
    g.game.get_farm().add_chicken();
    EXPECT_EQ(g.game.get_farm().get_chickens().at(0).get_position().x, free.x);
}

TEST(ActionHandlerTest, FurnitureBlocksTheWay) {
    OnePlayerGame g;
    g.game.add_item(1, Item(ItemType::CHAIR), 1);
    g.actions.use_item(1, {SEEDS_SLOT, {SPAWN_X + 1, SPAWN_Y}});
    EXPECT_EQ(g.game.move_player(1, Direction::RIGHT), MoveResult::BLOCKED);
}

TEST(ActionHandlerTest, RugsCanBeWalkedOver) {
    OnePlayerGame g;
    g.game.add_item(1, Item(ItemType::RUG), 1);
    g.actions.use_item(1, {SEEDS_SLOT, {SPAWN_X + 1, SPAWN_Y}});  // ocupa 2x2
    EXPECT_EQ(g.game.move_player(1, Direction::RIGHT), MoveResult::MOVED);
}

// La cama va solo adentro de la cabaña: afuera se avisa y no se pierde.
TEST(ActionHandlerTest, TheBedCannotBePlacedOutside) {
    OnePlayerGame g;
    expect_only_a_notice_to_player_1(g.actions.use_item(1, {BED_SLOT, {SPAWN_X + 1, SPAWN_Y}}));
    EXPECT_EQ(g.game.get_inventory(1)[BED_SLOT].item, ItemType::BED);
}

// La mesa ocupa 2x1: a la izquierda del jugador, su segunda baldosa es la de él.
TEST(ActionHandlerTest, BigFurnitureCannotCoverThePlayer) {
    OnePlayerGame g;
    g.game.add_item(1, Item(ItemType::TABLE), 1);
    expect_only_a_notice_to_player_1(g.actions.use_item(1, {SEEDS_SLOT, {SPAWN_X - 1, SPAWN_Y}}));
    EXPECT_FALSE(g.actions.use_item(1, {SEEDS_SLOT, {SPAWN_X + 1, SPAWN_Y}}).empty());
    EXPECT_EQ(g.game.get_inventory(1)[SEEDS_SLOT].item, ItemType::NONE);  // a la derecha, sí
}

// Arriba del jugador está la cabaña: el aviso dice cuánto ocupa el mueble.
TEST(ActionHandlerTest, TheNoticeSaysHowMuchRoomTheFurnitureNeeds) {
    OnePlayerGame g;
    g.game.add_item(1, Item(ItemType::TABLE), 1);
    const std::string aviso = expect_only_a_notice_to_player_1(
            g.actions.use_item(1, {SEEDS_SLOT, {SPAWN_X, SPAWN_Y - 1}}));
    EXPECT_NE(aviso.find("2x1"), std::string::npos) << aviso;
}

TEST(ActionHandlerTest, FurnitureTooFarAwayGetsANotice) {
    OnePlayerGame g;
    g.game.add_item(1, Item(ItemType::CHAIR), 1);
    expect_only_a_notice_to_player_1(g.actions.use_item(1, {SEEDS_SLOT, {SPAWN_X + 3, SPAWN_Y}}));
    EXPECT_EQ(g.game.get_inventory(1)[SEEDS_SLOT].item, ItemType::CHAIR);
}

// Con las herramientas no se avisa: un click lejos no es un error.
TEST(ActionHandlerTest, ToolsTooFarAwayDoNothing) {
    OnePlayerGame g;
    EXPECT_TRUE(g.actions.use_item(1, {SHOVEL_SLOT, {SPAWN_X + 3, SPAWN_Y}}).empty());
}

// --- Muebles en la cabaña ---
//
// El jugador entra subiendo desde el spawn (la puerta está justo arriba) y
// aparece en (7,13), arriba de la salida (7,14). Las paredes son el borde.

namespace {

void enter_cabin(OnePlayerGame& g) {
    ASSERT_EQ(g.game.move_player(1, Direction::UP), MoveResult::CHANGED_ZONE);
    ASSERT_EQ(g.game.get_player_zone(1).get_kind(), ZoneKind::CABIN);
}

}  // namespace

TEST(ActionHandlerTest, FurnitureCanBePlacedInsideTheCabin) {
    OnePlayerGame g;
    enter_cabin(g);
    g.game.add_item(1, Item(ItemType::CHAIR), 1);

    const std::vector<TargetedEvent> events = g.actions.use_item(1, {SEEDS_SLOT, {8, 13}});

    ASSERT_FALSE(events.empty());
    const auto* muebles = std::get_if<FurnitureEvent>(&events[0].event);
    ASSERT_NE(muebles, nullptr);
    ASSERT_EQ(muebles->furniture.size(), 1u);
    EXPECT_EQ(muebles->furniture[0].type, ItemType::CHAIR);
    EXPECT_EQ(muebles->furniture[0].zone, ZoneKind::CABIN);
    EXPECT_EQ(g.game.get_inventory(1)[SEEDS_SLOT].item, ItemType::NONE);
}

TEST(ActionHandlerTest, FurnitureBlocksTheWayInsideTheCabin) {
    OnePlayerGame g;
    enter_cabin(g);
    g.game.add_item(1, Item(ItemType::CHAIR), 1);
    g.actions.use_item(1, {SEEDS_SLOT, {8, 13}});
    EXPECT_EQ(g.game.move_player(1, Direction::RIGHT), MoveResult::BLOCKED);
}

// La cama ocupa 1x2: desde (6,12) hasta (6,13).
TEST(ActionHandlerTest, TheBedCanBePlacedInsideTheCabin) {
    OnePlayerGame g;
    enter_cabin(g);

    const std::vector<TargetedEvent> events = g.actions.use_item(1, {BED_SLOT, {6, 12}});

    ASSERT_FALSE(events.empty());
    const auto* muebles = std::get_if<FurnitureEvent>(&events[0].event);
    ASSERT_NE(muebles, nullptr);
    ASSERT_EQ(muebles->furniture.size(), 1u);
    EXPECT_EQ(muebles->furniture[0].type, ItemType::BED);
    EXPECT_EQ(muebles->furniture[0].zone, ZoneKind::CABIN);
    EXPECT_EQ(g.game.get_inventory(1)[BED_SLOT].item, ItemType::NONE);
    EXPECT_TRUE(g.game.get_farm().get_cabin().player_bed_contains(1, WorldPosition{6.5, 13.5}));
}

// Para dormir hay que pararse encima: la cama no bloquea el paso.
TEST(ActionHandlerTest, TheBedCanBeWalkedOn) {
    OnePlayerGame g;
    enter_cabin(g);
    g.actions.use_item(1, {BED_SLOT, {6, 12}});
    EXPECT_EQ(g.game.move_player(1, Direction::LEFT), MoveResult::MOVED);
}

TEST(ActionHandlerTest, OnlyOneBedPerPlayer) {
    OnePlayerGame g;
    enter_cabin(g);
    g.actions.use_item(1, {BED_SLOT, {6, 12}});
    g.game.add_item(1, Item(ItemType::BED), 1);  // cae en el slot de la primera
    const std::string aviso =
            expect_only_a_notice_to_player_1(g.actions.use_item(1, {BED_SLOT, {8, 12}}));
    EXPECT_NE(aviso.find("cama"), std::string::npos) << aviso;
    EXPECT_EQ(g.game.get_inventory(1)[BED_SLOT].item, ItemType::BED);  // no la perdió
}

TEST(ActionHandlerTest, FurnitureCannotGoOnTheCabinWalls) {
    OnePlayerGame g;
    enter_cabin(g);
    g.game.add_item(1, Item(ItemType::CHAIR), 1);
    expect_only_a_notice_to_player_1(g.actions.use_item(1, {SEEDS_SLOT, {6, 14}}));
    EXPECT_EQ(g.game.get_inventory(1)[SEEDS_SLOT].item, ItemType::CHAIR);
}

// Un mueble en la salida dejaría a todos encerrados.
TEST(ActionHandlerTest, FurnitureCannotGoOnTheCabinExit) {
    OnePlayerGame g;
    enter_cabin(g);
    g.game.add_item(1, Item(ItemType::CHAIR), 1);
    expect_only_a_notice_to_player_1(g.actions.use_item(1, {SEEDS_SLOT, {7, 14}}));
    EXPECT_EQ(g.game.get_inventory(1)[SEEDS_SLOT].item, ItemType::CHAIR);
}

// Los muebles de adentro y los de afuera viajan juntos, cada uno con su zona.
TEST(ActionHandlerTest, FurnitureEventHasBothZones) {
    OnePlayerGame g;
    g.game.add_item(1, Item(ItemType::CHAIR), 1);
    g.actions.use_item(1, {SEEDS_SLOT, {SPAWN_X + 1, SPAWN_Y}});
    enter_cabin(g);
    g.actions.use_item(1, {BED_SLOT, {6, 12}});

    const FurnitureEvent muebles = g.game.get_furniture();
    ASSERT_EQ(muebles.furniture.size(), 2u);
    int afuera = 0;
    int adentro = 0;
    for (const FurnitureInfo& mueble: muebles.furniture) {
        (mueble.zone == ZoneKind::CABIN ? adentro : afuera)++;
    }
    EXPECT_EQ(afuera, 1);
    EXPECT_EQ(adentro, 1);
}

// --- Acciones que ven todos ---

// Usar una herramienta se avisa a todos, aunque no tenga efecto (lejos, al aire).
TEST(ActionHandlerTest, UsingAToolIsShownToEveryone) {
    OnePlayerGame g;
    const Position lejos{SPAWN_X + 3, SPAWN_Y};
    const auto aviso = g.actions.tool_used(1, {SHOVEL_SLOT, lejos});
    ASSERT_TRUE(aviso.has_value());
    EXPECT_FALSE(aviso->recipient.has_value());  // a todos
    const auto* accion = std::get_if<PlayerActionEvent>(&aviso->event);
    ASSERT_NE(accion, nullptr);
    EXPECT_EQ(accion->id, 1);
    EXPECT_EQ(accion->item, ItemType::SHOVEL);
    EXPECT_EQ(accion->target.x, lejos.x);
}

// Las semillas y los muebles no son herramientas: no hay animación que mostrar.
TEST(ActionHandlerTest, OnlyToolsAreShown) {
    OnePlayerGame g;
    give_seeds(g.game, 1, ItemType::POTATO_SEED, 1);
    EXPECT_FALSE(g.actions.tool_used(1, {SEEDS_SLOT, {SPAWN_X + 1, SPAWN_Y}}).has_value());
}

// Desmayado no puede usar nada: tampoco se lo ve haciéndolo.
TEST(ActionHandlerTest, UnconsciousPlayersUseNoTools) {
    OnePlayerGame g;
    g.game.spend_energy(1, 1000);
    EXPECT_FALSE(g.actions.tool_used(1, {SHOVEL_SLOT, {SPAWN_X + 1, SPAWN_Y}}).has_value());
}

// --- Mina ---
// En test_map() se entra al nivel 1 de la caverna en (9, 9). El nivel ya trae
// sus propias rocas y enemigos: los tests miran solo lo que agregan en (8, 9).

namespace {

// Si entre las rocas del nivel hay una en (x, y).
bool has_rock_at(const RocksEvent& event, int16_t x, int16_t y) {
    return std::any_of(event.rocks.begin(), event.rocks.end(),
                       [x, y](const RockInfo& rock) { return rock.pos.x == x && rock.pos.y == y; });
}

// Si en el nivel hay un enemigo vivo en (x, y).
bool has_living_enemy_at(const EnemiesEvent& event, int16_t x, int16_t y) {
    return std::any_of(event.enemies.begin(), event.enemies.end(), [x, y](const EnemyInfo& e) {
        return e.alive && e.pos.x == x && e.pos.y == y;
    });
}

// Una partida con el jugador en el nivel 1 de la caverna, en (9, 9), y un
// esqueleto al lado, en (8, 9).
struct CaveFight {
    Game game{"test", 1, test_map()};
    Market market{game};
    ActionHandler actions{game, market};
    const ZoneId cave{ZoneKind::CAVE, 0};

    CaveFight() {
        game.add_player(1);
        for (int i = 0; i < 9 - SPAWN_X; ++i) game.move_player(1, Direction::RIGHT);
        for (int i = 0; i < 2; ++i) game.move_player(1, Direction::DOWN);
        for (int i = 0; i < 4; ++i) game.move_player(1, Direction::LEFT);
        const GameConfig config;
        game.get_mine().get_room(1).add_skeleton(Skeleton(
                config.skeleton, config.skeleton_resurrection_ms, WorldPosition{8.5, 9.5}));
    }
};

}  // namespace

TEST(ActionHandlerTest, PickaxeBreaksTheRockAfterEnoughHits) {
    Map map = test_map();
    map.cave[0].add_object({ObjectType::ORE_SPAWN, 8, 9});
    Game game("test", 1, std::move(map));
    Market market{game};
    ActionHandler actions{game, market};
    game.add_player(1);
    // Al nivel 1 de la caverna, en (9, 9), al lado de la roca.
    for (int i = 0; i < 9 - SPAWN_X; ++i) game.move_player(1, Direction::RIGHT);
    for (int i = 0; i < 2; ++i) game.move_player(1, Direction::DOWN);
    for (int i = 0; i < 4; ++i) game.move_player(1, Direction::LEFT);
    const ZoneId cave{ZoneKind::CAVE, 0};
    ASSERT_EQ(game.get_player_zone_id(1), cave);
    ASSERT_TRUE(has_rock_at(game.get_rocks(cave), 8, 9));

    const uint16_t initial_energy = game.get_status(1).energy;
    int hits = 0;
    // El oro, el más duro, sale en 12 golpes.
    while (has_rock_at(game.get_rocks(cave), 8, 9) && hits < 12) {
        EXPECT_FALSE(actions.use_item(1, {PICKAXE_SLOT, {8, 9}}).empty());
        ++hits;
    }
    EXPECT_FALSE(has_rock_at(game.get_rocks(cave), 8, 9));        // se rompió
    EXPECT_EQ(game.get_status(1).energy, initial_energy - hits);  // cada golpe cansa
    // Picar donde ya no hay roca no hace nada (ni cansa).
    EXPECT_TRUE(actions.use_item(1, {PICKAXE_SLOT, {8, 9}}).empty());
}

// Fuera de la caverna, el pico no hace nada (ni cansa).
TEST(ActionHandlerTest, PickaxeDoesNothingOutsideTheCave) {
    OnePlayerGame g;
    const uint16_t initial_energy = g.game.get_status(1).energy;
    EXPECT_TRUE(g.actions.use_item(1, {PICKAXE_SLOT, {SPAWN_X + 1, SPAWN_Y}}).empty());
    EXPECT_EQ(g.game.get_status(1).energy, initial_energy);
}

// Cada golpe cansa y todos ven al enemigo; con suficientes golpes, muere.
TEST(ActionHandlerTest, SwordKillsTheEnemyNextToThePlayer) {
    CaveFight f;
    ASSERT_EQ(f.game.get_player_zone_id(1), f.cave);
    ASSERT_TRUE(has_living_enemy_at(f.game.get_enemies(f.cave), 8, 9));

    const uint16_t initial_energy = f.game.get_status(1).energy;
    int hits = 0;
    while (has_living_enemy_at(f.game.get_enemies(f.cave), 8, 9) && hits < 10) {
        const std::vector<TargetedEvent> events = f.actions.use_item(1, {SWORD_SLOT, {8, 9}});
        ASSERT_FALSE(events.empty());
        EXPECT_FALSE(events[0].recipient.has_value());  // los enemigos, a todos
        ++hits;
        f.game.tick(1000);  // pasa el cooldown de ataque
    }
    EXPECT_FALSE(has_living_enemy_at(f.game.get_enemies(f.cave), 8, 9));
    EXPECT_EQ(f.game.get_status(1).energy, initial_energy - hits);  // cada golpe cansa
}

// Entre golpe y golpe hay que esperar el cooldown.
TEST(ActionHandlerTest, SwordHasACooldown) {
    CaveFight f;
    EXPECT_FALSE(f.actions.use_item(1, {SWORD_SLOT, {8, 9}}).empty());
    EXPECT_TRUE(f.actions.use_item(1, {SWORD_SLOT, {8, 9}}).empty());  // todavía no
    f.game.tick(1000);
    EXPECT_FALSE(f.actions.use_item(1, {SWORD_SLOT, {8, 9}}).empty());
}

// Pegarle al aire no hace nada (ni cansa).
TEST(ActionHandlerTest, SwordOnAnEmptyTileDoesNothing) {
    CaveFight f;
    const uint16_t initial_energy = f.game.get_status(1).energy;
    EXPECT_TRUE(f.actions.use_item(1, {SWORD_SLOT, {9, 8}}).empty());
    EXPECT_EQ(f.game.get_status(1).energy, initial_energy);
}

// Después de un golpe, todos ven cuánta vida le queda al enemigo (para su barra).
TEST(ActionHandlerTest, HitEnemyShowsItsRemainingHealth) {
    CaveFight f;
    const auto enemy_at = [&f]() {
        const std::vector<EnemyInfo> enemies = f.game.get_enemies(f.cave).enemies;
        const auto it = std::find_if(enemies.begin(), enemies.end(), [](const EnemyInfo& e) {
            return e.pos.x == 8 && e.pos.y == 9;
        });
        return it == enemies.end() ? EnemyInfo{} : *it;
    };
    const EnemyInfo before = enemy_at();
    ASSERT_GT(before.max_health, 0);
    EXPECT_EQ(before.health, before.max_health);  // sano

    f.actions.use_item(1, {SWORD_SLOT, {8, 9}});
    const EnemyInfo after = enemy_at();
    EXPECT_LT(after.health, before.health);
    EXPECT_EQ(after.max_health, before.max_health);
}

// El enemigo muerto suelta loot en su baldosa; al pisarla, el jugador lo junta.
TEST(ActionHandlerTest, KilledEnemiesLeaveLootThatCanBePickedUp) {
    CaveFight f;
    for (int hits = 0; has_living_enemy_at(f.game.get_enemies(f.cave), 8, 9) && hits < 10; ++hits) {
        f.actions.use_item(1, {SWORD_SLOT, {8, 9}});
        f.game.tick(1000);
    }
    const LootEvent loot = f.game.get_loot(f.cave);
    ASSERT_EQ(loot.drops.size(), 1u);
    EXPECT_EQ(loot.drops[0].x, 8);
    EXPECT_EQ(loot.drops[0].y, 9);

    EXPECT_FALSE(f.game.collect_loot(1));  // todavía no lo pisó
    ASSERT_EQ(f.game.move_player(1, Direction::LEFT), MoveResult::MOVED);
    EXPECT_TRUE(f.game.collect_loot(1));
    EXPECT_TRUE(f.game.get_loot(f.cave).drops.empty());
}

// Matar enemigos con la espada cuenta para el set de pelea: tres esqueletos en
// tres salas seguidas lo cumplen.
TEST(ActionHandlerTest, KillingSkeletonsCountsForTheCombatSet) {
    CaveFight f;
    for (int sala = 1; sala <= 3; ++sala) {
        f.actions.register_defeat(1, sala, EnemyDefeat{EnemyKind::SKELETON, sala, 0});
    }
    EXPECT_TRUE(f.game.get_community_center().get_combat_status().skeletons);
}

// El golpe de espada que mata anota la muerte: el esqueleto de la sala 1, más
// los de las salas 2 y 3, cumplen esa parte del set de pelea.
TEST(ActionHandlerTest, SwordKillIsRegistered) {
    CaveFight f;
    for (int golpes = 0; golpes < 10 && has_living_enemy_at(f.game.get_enemies(f.cave), 8, 9);
         ++golpes) {
        f.actions.use_item(1, {SWORD_SLOT, {8, 9}});
        f.game.tick(1000);  // pasa el cooldown
    }
    ASSERT_FALSE(has_living_enemy_at(f.game.get_enemies(f.cave), 8, 9));
    f.actions.register_defeat(1, 2, EnemyDefeat{EnemyKind::SKELETON, 90, 0});
    f.actions.register_defeat(1, 3, EnemyDefeat{EnemyKind::SKELETON, 91, 0});
    EXPECT_TRUE(f.game.get_community_center().get_combat_status().skeletons);
}

// El cofre abandonado da su oro una sola vez; todos lo ven abierto.
TEST(ActionHandlerTest, MineChestGivesItsGoldOnce) {
    CaveFight f;
    f.game.get_mine().get_room(1).place_chest(8, 8, 40);  // en diagonal al jugador
    const uint32_t gold_before = f.game.get_status(1).gold;

    const std::vector<TargetedEvent> events = f.actions.interact(1, {{8, 8}});

    EXPECT_EQ(f.game.get_status(1).gold, gold_before + 40);
    ASSERT_FALSE(events.empty());
    EXPECT_FALSE(events[0].recipient.has_value());  // los cofres, a todos
    const auto* chests = std::get_if<MineChestsEvent>(&events[0].event);
    ASSERT_NE(chests, nullptr);
    const bool opened = std::any_of(
            chests->chests.begin(), chests->chests.end(),
            [](const MineChestInfo& c) { return c.pos.x == 8 && c.pos.y == 8 && c.opened; });
    EXPECT_TRUE(opened);

    f.actions.interact(1, {{8, 8}});  // ya está vacío
    EXPECT_EQ(f.game.get_status(1).gold, gold_before + 40);
}

// El cofre no bloquea el paso: se puede pisar, y abrirlo desde encima.
TEST(ActionHandlerTest, MineChestCanBeWalkedOver) {
    CaveFight f;
    f.game.get_mine().get_room(1).place_chest(9, 8, 10);  // arriba del jugador
    ASSERT_EQ(f.game.move_player(1, Direction::UP), MoveResult::MOVED);
    const uint32_t gold_before = f.game.get_status(1).gold;
    f.actions.interact(1, {{9, 8}});  // parado encima
    EXPECT_EQ(f.game.get_status(1).gold, gold_before + 10);
}
