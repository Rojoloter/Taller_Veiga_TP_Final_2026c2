#include "server/handlers/market.h"

#include <algorithm>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "server/game_logic/farm/chicken.h"
#include "server/game_logic/farm/cow.h"
#include "server/game_logic/farm/crop_quality.h"
#include "server/game_logic/inventory/item.h"
#include "tests/test_maps.h"

namespace {

constexpr uint8_t FIRST_FREE_SLOT = 5;  // los slots 0 a 3 son las herramientas

// El mapa de prueba con `near` al lado de la puerta del pueblo y, si se pide,
// `far` a tres baldosas (lejos). test_map() ya trae a los cuatro comerciantes:
// se los saca primero, para ubicarlos donde el test los necesita.
Map town_map(ObjectType near, std::optional<ObjectType> far) {
    Map map = test_map();
    for (const ObjectType merchant: {ObjectType::PIERRE, ObjectType::CLINT, ObjectType::MARNIE,
                                     ObjectType::ROBIN}) {
        if (const std::optional<MapObject> placed = map.town.find_object(merchant)) {
            map.town.remove_object(placed->x, placed->y);
        }
    }
    map.town.add_object({near, 28, 12});  // ocupa (28, 12) y (28, 13)
    if (far) {
        map.town.add_object({*far, 26, 12});
    }
    return map;
}

// El jugador 1, parado en la puerta del pueblo (29, 14), con 1000 de oro de más.
struct TownGame {
    Game game;
    Market market;

    explicit TownGame(ObjectType near, std::optional<ObjectType> far = std::nullopt):
            game("test", 1, town_map(near, far)), market(game) {
        game.add_player(1);  // (4, 7) en la granja
        for (int i = 0; i < 9 - SPAWN_X; ++i) {
            game.move_player(1, Direction::RIGHT);  // hasta x = 9, la columna de la puerta
        }
        for (int i = 0; i < 2; ++i) {
            game.move_player(1, Direction::DOWN);  // el segundo paso lo lleva al pueblo
        }
        game.get_player(1).add_gold_coins(1000);
    }
};

const ChatMessageEvent& first_message(const std::vector<TargetedEvent>& events) {
    return std::get<ChatMessageEvent>(events.at(0).event);
}

template <typename T>
bool has_event(const std::vector<TargetedEvent>& events) {
    for (const TargetedEvent& targeted: events) {
        if (std::holds_alternative<T>(targeted.event)) {
            return true;
        }
    }
    return false;
}

}  // namespace

// --- Hablar con un comerciante ---

TEST(MarketTest, CommandsNeedTalkingToAMerchantFirst) {
    TownGame t(ObjectType::PIERRE);
    const std::vector<TargetedEvent> events = t.market.handle(1, "comprar", "semilla_papa 1");
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(first_message(events).kind, ChatKind::SYSTEM);
}

TEST(MarketTest, GreetingComesFromTheMerchant) {
    TownGame t(ObjectType::PIERRE);
    const std::vector<TargetedEvent> events = t.market.greet(1, ObjectType::PIERRE);
    ASSERT_FALSE(events.empty());
    EXPECT_EQ(events[0].recipient, std::optional<PlayerId>(1));
    EXPECT_EQ(first_message(events).kind, ChatKind::MERCHANT);
    EXPECT_EQ(first_message(events).from, "Pierre");
}

TEST(MarketTest, FarMerchantsDoNotAnswer) {
    TownGame t(ObjectType::PIERRE, ObjectType::CLINT);
    EXPECT_TRUE(t.market.greet(1, ObjectType::CLINT).empty());
}

TEST(MarketTest, TalkingCostsEnergy) {
    TownGame t(ObjectType::PIERRE);
    const uint16_t before = t.game.get_status(1).energy;
    t.market.greet(1, ObjectType::PIERRE);
    EXPECT_EQ(t.game.get_status(1).energy, before - 1);
}

TEST(MarketTest, WalkingAwayEndsTheConversation) {
    TownGame t(ObjectType::PIERRE);
    t.market.greet(1, ObjectType::PIERRE);
    for (int i = 0; i < 3; ++i) {
        t.game.move_player(1, Direction::LEFT);  // (26, 14): lejos de Pierre
    }
    const std::vector<TargetedEvent> events = t.market.handle(1, "consultar_catalogo", "");
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(first_message(events).kind, ChatKind::SYSTEM);
}

// --- Pierre ---

TEST(MarketTest, BuyingSeedsCostsGold) {
    TownGame t(ObjectType::PIERRE);
    t.market.greet(1, ObjectType::PIERRE);
    const uint32_t before = t.game.get_status(1).gold;

    const std::vector<TargetedEvent> events = t.market.handle(1, "comprar", "semilla_papa 3");

    EXPECT_EQ(t.game.get_status(1).gold, before - 3 * 9);
    EXPECT_EQ(t.game.get_inventory(1)[FIRST_FREE_SLOT].item, ItemType::POTATO_SEED);
    EXPECT_EQ(t.game.get_inventory(1)[FIRST_FREE_SLOT].quantity, 3);
    EXPECT_TRUE(has_event<InventoryUpdatedEvent>(events));
    EXPECT_TRUE(has_event<PlayerStatusEvent>(events));  // con el oro nuevo
}

TEST(MarketTest, CannotBuyWithoutEnoughGold) {
    TownGame t(ObjectType::PIERRE);
    Player& player = t.game.get_player(1);
    player.spend_gold_coins(player.get_gold_coins());
    t.market.greet(1, ObjectType::PIERRE);

    const std::vector<TargetedEvent> events = t.market.handle(1, "comprar", "semilla_calabaza 1");

    EXPECT_EQ(first_message(events).kind, ChatKind::MERCHANT);  // le explica por qué no
    EXPECT_EQ(t.game.get_inventory(1)[FIRST_FREE_SLOT].item, ItemType::NONE);
}

TEST(MarketTest, PierreDoesNotSellMinerals) {
    TownGame t(ObjectType::PIERRE);
    t.market.greet(1, ObjectType::PIERRE);
    const uint32_t before = t.game.get_status(1).gold;
    t.market.handle(1, "comprar", "orbe_oro 1");
    EXPECT_EQ(t.game.get_status(1).gold, before);
    EXPECT_EQ(t.game.get_inventory(1)[FIRST_FREE_SLOT].item, ItemType::NONE);
}

TEST(MarketTest, UnknownProductsAreRejected) {
    TownGame t(ObjectType::PIERRE);
    t.market.greet(1, ObjectType::PIERRE);
    const std::vector<TargetedEvent> events = t.market.handle(1, "comprar", "dragon 1");
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(first_message(events).kind, ChatKind::MERCHANT);
}

TEST(MarketTest, SellingCropsPaysByQuality) {
    TownGame t(ObjectType::PIERRE);
    t.game.add_item(1, Item(ItemType::POTATO, CropQuality::EXCELLENT), 2);
    t.market.greet(1, ObjectType::PIERRE);
    const uint32_t before = t.game.get_status(1).gold;

    t.market.handle(1, "vender", "papa 2");

    EXPECT_EQ(t.game.get_status(1).gold, before + 2 * 18 * 2);  // excelente: x2
    EXPECT_EQ(t.game.get_inventory(1)[FIRST_FREE_SLOT].item, ItemType::NONE);
}

TEST(MarketTest, SellsTheLowerQualityFirst) {
    TownGame t(ObjectType::PIERRE);
    t.game.add_item(1, Item(ItemType::POTATO, CropQuality::PERFECT), 1);  // slot 4
    t.game.add_item(1, Item(ItemType::POTATO, CropQuality::BASE), 1);     // slot 5
    t.market.greet(1, ObjectType::PIERRE);
    const uint32_t before = t.game.get_status(1).gold;

    t.market.handle(1, "vender", "papa 1");

    EXPECT_EQ(t.game.get_status(1).gold, before + 18);  // vendió la base
    EXPECT_EQ(t.game.get_inventory(1)[FIRST_FREE_SLOT].quality, ItemQuality::PERFECT);
    EXPECT_EQ(t.game.get_inventory(1)[FIRST_FREE_SLOT + 1].item, ItemType::NONE);
}

// --- Clint ---

TEST(MarketTest, ClintBuysMinerals) {
    TownGame t(ObjectType::CLINT);
    t.game.add_item(1, Item(ItemType::COAL), 5);
    t.market.greet(1, ObjectType::CLINT);
    const uint32_t before = t.game.get_status(1).gold;
    t.market.handle(1, "vender", "orbe_carbon 5");
    EXPECT_EQ(t.game.get_status(1).gold, before + 5 * 10);
}

TEST(MarketTest, ClintDoesNotBuyCrops) {
    TownGame t(ObjectType::CLINT);
    t.game.add_item(1, Item(ItemType::POTATO, CropQuality::BASE), 1);
    t.market.greet(1, ObjectType::CLINT);
    const uint32_t before = t.game.get_status(1).gold;
    t.market.handle(1, "vender", "papa 1");
    EXPECT_EQ(t.game.get_status(1).gold, before);
    EXPECT_EQ(t.game.get_inventory(1)[FIRST_FREE_SLOT].item, ItemType::POTATO);
}

TEST(MarketTest, CannotSellMoreThanYouHave) {
    TownGame t(ObjectType::CLINT);
    t.game.add_item(1, Item(ItemType::COAL), 2);
    t.market.greet(1, ObjectType::CLINT);
    const uint32_t before = t.game.get_status(1).gold;
    t.market.handle(1, "vender", "orbe_carbon 3");
    EXPECT_EQ(t.game.get_status(1).gold, before);
    EXPECT_EQ(t.game.get_inventory(1)[FIRST_FREE_SLOT].quantity, 2);
}

// --- Marnie ---

TEST(MarketTest, MarnieSellsAnimalsForTheFarm) {
    TownGame t(ObjectType::MARNIE);
    t.market.greet(1, ObjectType::MARNIE);
    const uint32_t before = t.game.get_status(1).gold;
    t.market.handle(1, "comprar", "vaca 2");
    EXPECT_EQ(t.game.get_farm().get_cow_count(), 2);
    EXPECT_EQ(t.game.get_status(1).gold, before - 2 * Cow::get_sell_price());
}

TEST(MarketTest, SellingAnimalsTakesThemFromTheFarm) {
    TownGame t(ObjectType::MARNIE);
    t.market.greet(1, ObjectType::MARNIE);
    const uint32_t before = t.game.get_status(1).gold;
    t.market.handle(1, "comprar", "gallina 1");
    t.market.handle(1, "vender", "gallina 1");
    EXPECT_EQ(t.game.get_farm().get_chicken_count(), 0);
    EXPECT_EQ(t.game.get_status(1).gold, before);  // al mismo precio
}

// --- Robin ---

TEST(MarketTest, RobinGreets) {
    TownGame t(ObjectType::ROBIN);
    const std::vector<TargetedEvent> events = t.market.greet(1, ObjectType::ROBIN);
    ASSERT_FALSE(events.empty());
    EXPECT_EQ(first_message(events).from, "Robin");
}

TEST(MarketTest, RobinOffersSevenProductsADay) {
    TownGame t(ObjectType::ROBIN);
    t.market.greet(1, ObjectType::ROBIN);
    const std::string catalog = first_message(t.market.handle(1, "consultar_catalogo", "")).text;
    // "Hoy vendo: a 1, b 2, ...": 7 productos, 6 comas.
    EXPECT_EQ(std::count(catalog.begin(), catalog.end(), ','), 6);
}

TEST(MarketTest, BuyingFurnitureFromRobin) {
    TownGame t(ObjectType::ROBIN);
    t.market.greet(1, ObjectType::ROBIN);
    const uint32_t before = t.game.get_status(1).gold;
    t.market.handle(1, "comprar", "silla 1");  // el día 1 la silla está en el catálogo
    EXPECT_EQ(t.game.get_status(1).gold, before - 25);
    EXPECT_EQ(t.game.get_inventory(1)[FIRST_FREE_SLOT].item, ItemType::CHAIR);
}

// El día 1 vende los primeros 7: el cuadro queda afuera.
TEST(MarketTest, RobinDoesNotSellWhatIsNotInTodaysCatalog) {
    TownGame t(ObjectType::ROBIN);
    t.market.greet(1, ObjectType::ROBIN);
    const uint32_t before = t.game.get_status(1).gold;
    const std::vector<TargetedEvent> events = t.market.handle(1, "comprar", "cuadro 1");
    EXPECT_EQ(first_message(events).kind, ChatKind::MERCHANT);
    EXPECT_EQ(t.game.get_status(1).gold, before);
    EXPECT_EQ(t.game.get_inventory(1)[FIRST_FREE_SLOT].item, ItemType::NONE);
}

TEST(MarketTest, RobinDoesNotBuy) {
    TownGame t(ObjectType::ROBIN);
    t.game.add_item(1, Item(ItemType::COAL), 1);
    t.market.greet(1, ObjectType::ROBIN);
    const uint32_t before = t.game.get_status(1).gold;
    t.market.handle(1, "vender", "orbe_carbon 1");
    EXPECT_EQ(t.game.get_status(1).gold, before);
    EXPECT_EQ(t.game.get_inventory(1)[FIRST_FREE_SLOT].item, ItemType::COAL);
}
