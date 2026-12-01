#include "server/handlers/chest_handler.h"

#include <algorithm>
#include <optional>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "common/messages/events.h"
#include "common/messages/types.h"
#include "server/game_logic/inventory/item.h"
#include "tests/test_maps.h"

namespace {

constexpr PlayerId ANA = 1;
constexpr PlayerId BETO = 2;
constexpr uint8_t EGGS_SLOT = 5;  // El primer slot libre (después de herramientas y cama).
const Position CHEST_TILE{SPAWN_X + 1, SPAWN_Y};  // Al lado de donde aparecen.

// Dos jugadores al lado de un cofre de la granja; Ana tiene 3 huevos.
struct ChestNearby {
    Game game{"test", 2, test_map()};
    ChestHandler chests{game};
    ChestNearby() {
        game.add_player(ANA);
        game.add_player(BETO);
        game.get_farm().place_chest(Chest(WorldPosition{static_cast<double>(CHEST_TILE.x),
                                                        static_cast<double>(CHEST_TILE.y)}),
                                    game.get_player_zone(ANA));
        game.add_item(ANA, Item(ItemType::EGG), 3);
    }
};

// El contenido del cofre que le llegó a un jugador, si le llegó.
std::optional<ChestContents> contents_for(const std::vector<TargetedEvent>& eventos, PlayerId id) {
    for (const TargetedEvent& evento: eventos) {
        const auto* cofre = std::get_if<ChestContentsEvent>(&evento.event);
        if (cofre && evento.recipient == std::optional<PlayerId>(id)) {
            return cofre->contents;
        }
    }
    return std::nullopt;
}

bool got(const std::vector<TargetedEvent>& eventos, PlayerId id, bool (*es)(const ServerMessage&)) {
    return std::any_of(eventos.begin(), eventos.end(), [id, es](const TargetedEvent& e) {
        return e.recipient == std::optional<PlayerId>(id) && es(e.event);
    });
}

bool is_inventory(const ServerMessage& m) {
    return std::holds_alternative<InventoryUpdatedEvent>(m);
}
bool is_closed(const ServerMessage& m) { return std::holds_alternative<ChestClosedEvent>(m); }

}  // namespace

// Click derecho en el cofre: le llega su contenido (vacío, al principio).
TEST(ChestHandlerTest, OpeningShowsTheContents) {
    ChestNearby t;
    const auto eventos = t.chests.open(ANA, CHEST_TILE);
    ASSERT_TRUE(eventos.has_value());
    const auto contenido = contents_for(*eventos, ANA);
    ASSERT_TRUE(contenido.has_value());
    EXPECT_TRUE(std::all_of(contenido->begin(), contenido->end(),
                            [](const InventorySlot& s) { return s.item == ItemType::NONE; }));
}

// Donde no hay cofre, el click es una interacción común (lo atiende ActionHandler).
TEST(ChestHandlerTest, NoChestThereIsNotForUs) {
    ChestNearby t;
    EXPECT_FALSE(t.chests.open(ANA, {SPAWN_X - 1, SPAWN_Y}).has_value());
}

TEST(ChestHandlerTest, StoringMovesTheItemsIntoTheChest) {
    ChestNearby t;
    t.chests.open(ANA, CHEST_TILE);
    const auto eventos = t.chests.move(ANA, {true, EGGS_SLOT, 3});

    const auto contenido = contents_for(eventos, ANA);
    ASSERT_TRUE(contenido.has_value());
    EXPECT_EQ((*contenido)[0].item, ItemType::EGG);
    EXPECT_EQ((*contenido)[0].quantity, 3);
    EXPECT_EQ(t.game.get_inventory(ANA)[EGGS_SLOT].item, ItemType::NONE);
    EXPECT_TRUE(got(eventos, ANA, is_inventory));
}

TEST(ChestHandlerTest, WithdrawingBringsThemBack) {
    ChestNearby t;
    t.chests.open(ANA, CHEST_TILE);
    t.chests.move(ANA, {true, EGGS_SLOT, 3});
    const auto eventos = t.chests.move(ANA, {false, 0, 2});  // Dos de los tres.

    EXPECT_EQ((*contents_for(eventos, ANA))[0].quantity, 1);
    EXPECT_EQ(t.game.get_inventory(ANA)[EGGS_SLOT].item, ItemType::EGG);
    EXPECT_EQ(t.game.get_inventory(ANA)[EGGS_SLOT].quantity, 2);
}

// Si dos lo tienen abierto, los dos ven lo que cambia.
TEST(ChestHandlerTest, EveryoneWithTheChestOpenSeesTheChanges) {
    ChestNearby t;
    t.chests.open(ANA, CHEST_TILE);
    t.chests.open(BETO, CHEST_TILE);
    const auto eventos = t.chests.move(ANA, {true, EGGS_SLOT, 3});
    ASSERT_TRUE(contents_for(eventos, BETO).has_value());
    EXPECT_EQ((*contents_for(eventos, BETO))[0].item, ItemType::EGG);
    EXPECT_FALSE(got(eventos, BETO, is_inventory));  // Su inventario no cambió.
}

// Sin un cofre abierto (o después de cerrarlo), no se puede pasar nada.
TEST(ChestHandlerTest, NothingMovesWithTheChestClosed) {
    ChestNearby t;
    EXPECT_TRUE(t.chests.move(ANA, {true, EGGS_SLOT, 3}).empty());
    t.chests.open(ANA, CHEST_TILE);
    t.chests.close(ANA);
    EXPECT_TRUE(t.chests.move(ANA, {true, EGGS_SLOT, 3}).empty());
    EXPECT_EQ(t.game.get_inventory(ANA)[EGGS_SLOT].quantity, 3);
}

// Un casillero vacío no hace nada.
TEST(ChestHandlerTest, EmptySlotDoesNothing) {
    ChestNearby t;
    t.chests.open(ANA, CHEST_TILE);
    EXPECT_TRUE(t.chests.move(ANA, {false, 7, 1}).empty());
}

// Lejos del cofre no se abre: se avisa por qué.
TEST(ChestHandlerTest, MustBeNextToTheChest) {
    ChestNearby t;
    t.game.move_player(ANA, Direction::LEFT);
    t.game.move_player(ANA, Direction::LEFT);
    const auto eventos = t.chests.open(ANA, CHEST_TILE);
    ASSERT_TRUE(eventos.has_value());
    EXPECT_FALSE(contents_for(*eventos, ANA).has_value());
    EXPECT_EQ(eventos->size(), 1u);  // Solo el aviso.
}

// Al alejarse, el cofre se cierra solo.
TEST(ChestHandlerTest, WalkingAwayClosesIt) {
    ChestNearby t;
    t.chests.open(ANA, CHEST_TILE);
    EXPECT_TRUE(t.chests.on_player_moved(ANA).empty());  // Sigue al lado.
    t.game.move_player(ANA, Direction::LEFT);            // Queda a dos baldosas.
    EXPECT_TRUE(got(t.chests.on_player_moved(ANA), ANA, is_closed));
    EXPECT_TRUE(t.chests.move(ANA, {true, EGGS_SLOT, 3}).empty());  // Ya está cerrado.
}
