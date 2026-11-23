#include "server/community_center_handler.h"

#include <algorithm>
#include <numeric>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "server/chat_handler.h"
#include "server/game_logic/inventory/item.h"
#include "tests/test_maps.h"

namespace {

constexpr PlayerId ANA = 1;
// Una baldosa del edificio (que va de (17, 4) a (28, 13)).
const Position EDIFICIO{20, 8};

// El mapa de prueba con el centro comunitario pegado a la puerta del pueblo.
Map town_with_center() {
    Map map = test_map();
    const std::optional<MapObject> centro = map.town.find_object(ObjectType::COMMUNITY_CENTER);
    map.town.remove_object(centro->x, centro->y);
    map.town.add_object({ObjectType::COMMUNITY_CENTER, 17, 4});
    return map;
}

// Ana, en la puerta del pueblo (29, 14), al lado del centro comunitario.
struct AtTheCenter {
    Game game{"test", 1, town_with_center()};
    CommunityCenterHandler centro{game};

    AtTheCenter() {
        game.add_player(ANA);
        for (int i = 0; i < 9 - SPAWN_X; ++i) {
            game.move_player(ANA, Direction::RIGHT);  // hasta la columna de la puerta
        }
        for (int i = 0; i < 2; ++i) {
            game.move_player(ANA, Direction::DOWN);  // el segundo paso lo lleva al pueblo
        }
    }

    // Tocó el edificio y puede donar.
    void visit() { centro.greet(ANA, EDIFICIO); }

    int count(ItemType objeto) const {
        const Inventory inventario = game.get_inventory(ANA);
        return std::accumulate(inventario.begin(), inventario.end(), 0,
                               [objeto](int total, const InventorySlot& slot) {
                                   return slot.item == objeto ? total + slot.quantity : total;
                               });
    }
};

// Todo lo que dicen los mensajes del chat de los eventos, juntos.
std::string all_text(const std::vector<TargetedEvent>& eventos) {
    std::string texto;
    for (const TargetedEvent& evento: eventos) {
        if (const auto* chat = std::get_if<ChatMessageEvent>(&evento.event)) {
            texto += chat->text + "\n";
        }
    }
    return texto;
}

bool says(const std::vector<TargetedEvent>& eventos, const std::string& parte) {
    return all_text(eventos).find(parte) != std::string::npos;
}

}  // namespace

// --- Tocar el edificio ---

TEST(CommunityCenterHandlerTest, TouchingTheBuildingExplainsHowToDonate) {
    AtTheCenter t;
    ASSERT_EQ(t.game.get_player_zone_id(ANA).kind, ZoneKind::TOWN);
    const auto eventos = t.centro.greet(ANA, EDIFICIO);
    ASSERT_TRUE(eventos.has_value());
    EXPECT_TRUE(says(*eventos, "/donar"));
}

// En otra baldosa el click no es para el centro comunitario.
TEST(CommunityCenterHandlerTest, OtherTilesAreNotTheCenter) {
    AtTheCenter t;
    EXPECT_FALSE(t.centro.greet(ANA, {29, 13}).has_value());
}

TEST(CommunityCenterHandlerTest, MustTouchTheBuildingFirst) {
    AtTheCenter t;
    t.game.add_item(ANA, Item(ItemType::EGG), 3);
    EXPECT_TRUE(says(t.centro.donate(ANA, "huevo 3"), "tocá el centro comunitario"));
    EXPECT_EQ(t.count(ItemType::EGG), 3);
}

// --- Donar objetos ---

TEST(CommunityCenterHandlerTest, DonatingItemsTakesThemFromTheInventory) {
    AtTheCenter t;
    t.visit();
    t.game.add_item(ANA, Item(ItemType::EGG), 6);
    const auto eventos = t.centro.donate(ANA, "huevo 4");
    EXPECT_EQ(t.count(ItemType::EGG), 2);
    EXPECT_EQ(t.game.get_community_center().get_remaining_quantity(
                      CommunitySetType::ANIMAL_PRODUCTS, ItemType::EGG),
              6);
    EXPECT_TRUE(says(eventos, "Faltan 6"));
}

// Si dona de más, solo se usa lo que falta; al completarlo, se avisa a todos.
TEST(CommunityCenterHandlerTest, CompletingASetIsAnnouncedToEveryone) {
    AtTheCenter t;
    t.visit();
    t.game.add_item(ANA, Item(ItemType::COAL), 15);
    t.game.add_item(ANA, Item(ItemType::LAPIS_LAZULI), 7);
    t.game.add_item(ANA, Item(ItemType::SILVER), 5);
    t.game.add_item(ANA, Item(ItemType::GOLD), 3);
    t.centro.donate(ANA, "orbe_carbon 15");  // Pide 10.
    EXPECT_EQ(t.count(ItemType::COAL), 5);
    t.centro.donate(ANA, "orbe_lapislazuli 7");
    t.centro.donate(ANA, "orbe_plata 5");
    const auto eventos = t.centro.donate(ANA, "orbe_oro 3");

    EXPECT_TRUE(t.game.get_community_center().is_set_complete(CommunitySetType::MINERALS));
    const bool a_todos = std::any_of(eventos.begin(), eventos.end(), [](const TargetedEvent& e) {
        return !e.recipient.has_value() && std::holds_alternative<ChatMessageEvent>(e.event);
    });
    EXPECT_TRUE(a_todos);
    EXPECT_TRUE(says(t.centro.donate(ANA, "orbe_carbon 1"), "Ya no hace falta"));
}

// Los cultivos tienen que ser de calidad increíble o perfecta.
TEST(CommunityCenterHandlerTest, CropsMustBeIncredibleOrPerfect) {
    AtTheCenter t;
    t.visit();
    t.game.add_item(ANA, Item(ItemType::POTATO, CropQuality::BASE), 3);
    EXPECT_TRUE(says(t.centro.donate(ANA, "papa 3"), "increíble o perfecta"));
    EXPECT_EQ(t.count(ItemType::POTATO), 3);

    t.game.add_item(ANA, Item(ItemType::POTATO, CropQuality::PERFECT), 2);
    t.centro.donate(ANA, "papa 3");           // Solo hay 2 que sirven.
    EXPECT_EQ(t.count(ItemType::POTATO), 3);  // Quedan las 3 base.
    EXPECT_EQ(t.game.get_community_center().get_remaining_quantity(CommunitySetType::CROPS,
                                                                   ItemType::POTATO),
              1);
}

TEST(CommunityCenterHandlerTest, UnknownOrUnwantedProducts) {
    AtTheCenter t;
    t.visit();
    EXPECT_TRUE(says(t.centro.donate(ANA, "pizza 2"), "No conozco"));
    EXPECT_TRUE(says(t.centro.donate(ANA, "silla 1"), "no pide"));
    EXPECT_TRUE(says(t.centro.donate(ANA, "huevo 2"), "No tenés"));
    EXPECT_TRUE(says(t.centro.donate(ANA, "huevo"), "No te entendí"));
}

// --- Donar oro ---

TEST(CommunityCenterHandlerTest, DonatingGold) {
    AtTheCenter t;
    t.visit();
    t.game.get_player(ANA).add_gold_coins(1000);
    const int antes = t.game.get_player(ANA).get_gold_coins();
    const auto eventos = t.centro.donate(ANA, "oro 500");
    EXPECT_EQ(t.game.get_player(ANA).get_gold_coins(), antes - 500);
    EXPECT_EQ(t.game.get_community_center().get_remaining_gold(), 9500);
    EXPECT_TRUE(says(eventos, "Faltan 9500"));
    // Con lo que no tiene, no.
    EXPECT_TRUE(says(t.centro.donate(ANA, "oro 9000"), "No tenés"));
    EXPECT_EQ(t.game.get_community_center().get_remaining_gold(), 9500);
}

// --- Desde el chat ---

TEST(CommunityCenterHandlerTest, DonarIsAChatCommand) {
    AtTheCenter t;
    Market market{t.game};
    CheatHandler cheats{t.game};
    ChatHandler chat{market, cheats, t.centro};
    chat.add_player(ANA, "Ana");
    t.visit();
    t.game.add_item(ANA, Item(ItemType::MILK), 2);
    chat.handle(ANA, "/donar leche 2");
    EXPECT_EQ(t.count(ItemType::MILK), 0);
}
