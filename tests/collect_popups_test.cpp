#include "client/game/collect_popups.h"

#include <vector>

#include <gtest/gtest.h>

#include "common/messages/types.h"
#include "common/messages/world_events.h"

namespace {

const AnimalInfo VACA_CON_LECHE{1, AnimalKind::COW, Position{3, 4}, true};
const AnimalInfo VACA_SIN_LECHE{1, AnimalKind::COW, Position{3, 4}, false};
const AnimalInfo GALLINA_CON_HUEVOS{2, AnimalKind::CHICKEN, Position{6, 4}, true};
const AnimalInfo GALLINA_SIN_HUEVOS{2, AnimalKind::CHICKEN, Position{6, 4}, false};

Inventory with(ItemType objeto, uint8_t cantidad) {
    Inventory inventario{};
    inventario[5] = InventorySlot{objeto, cantidad, ItemQuality::NONE};
    return inventario;
}

}  // namespace

// Ordeñé: el ícono de la leche sale de la vaca, con lo que ganó mi inventario.
TEST(CollectPopups, MilkingShowsTheMilkOverTheCow) {
    CollectPopups popups;
    popups.on_inventory(Inventory{}, with(ItemType::MILK, 1), 100);
    popups.on_animals({VACA_CON_LECHE}, {VACA_SIN_LECHE}, 110);

    const auto& activos = popups.active(110);
    ASSERT_EQ(activos.size(), 1u);
    EXPECT_EQ(activos[0].item, ItemType::MILK);
    EXPECT_EQ(activos[0].pos.x, 3);
    EXPECT_EQ(activos[0].cantidad, 1);
}

// Los huevos se juntan todos juntos: la cantidad es lo que ganó el inventario.
TEST(CollectPopups, EggsShowHowManyIGot) {
    CollectPopups popups;
    popups.on_inventory(with(ItemType::EGG, 2), with(ItemType::EGG, 5), 0);
    popups.on_animals({GALLINA_CON_HUEVOS}, {GALLINA_SIN_HUEVOS}, 10);
    ASSERT_EQ(popups.active(10).size(), 1u);
    EXPECT_EQ(popups.active(10)[0].item, ItemType::EGG);
    EXPECT_EQ(popups.active(10)[0].cantidad, 3);
}

// Si recolectó otro jugador, se ve el ícono pero sin cantidad.
TEST(CollectPopups, SomeoneElseCollectingShowsNoAmount) {
    CollectPopups popups;
    popups.on_animals({VACA_CON_LECHE}, {VACA_SIN_LECHE}, 0);
    ASSERT_EQ(popups.active(0).size(), 1u);
    EXPECT_EQ(popups.active(0)[0].cantidad, 0);
}

// Lo que gané por otro lado (un regalo) no se le pega a una recolección que llega mucho después.
TEST(CollectPopups, OldGainsAreNotAttachedToAnimals) {
    CollectPopups popups;
    popups.on_inventory(Inventory{}, with(ItemType::MILK, 1), 0);
    popups.on_animals({VACA_CON_LECHE}, {VACA_SIN_LECHE}, 5000);
    EXPECT_EQ(popups.active(5000)[0].cantidad, 0);
}

// Que un animal tenga producto (empezó el día) o que se compre uno nuevo no es recolectar.
TEST(CollectPopups, OnlyLosingTheProductCounts) {
    CollectPopups popups;
    popups.on_animals({VACA_SIN_LECHE}, {VACA_CON_LECHE}, 0);
    popups.on_animals({}, {GALLINA_SIN_HUEVOS}, 0);
    EXPECT_TRUE(popups.active(0).empty());
}

TEST(CollectPopups, DisappearsAfterItsDuration) {
    CollectPopups popups;
    popups.on_animals({VACA_CON_LECHE}, {VACA_SIN_LECHE}, 1000);
    EXPECT_EQ(popups.active(1000 + CollectPopups::DURACION_MS - 1).size(), 1u);
    EXPECT_TRUE(popups.active(1000 + CollectPopups::DURACION_MS).empty());
}
