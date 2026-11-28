#include "server/handlers/community_center_handler.h"

#include <algorithm>
#include <numeric>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "common/map/map.h"
#include "common/messages/player_events.h"
#include "common/messages/types.h"
#include "common/messages/world_events.h"
#include "server/handlers/chat_handler.h"
#include "server/game_logic/inventory/item.h"
#include "tests/test_maps.h"

namespace {

constexpr PlayerId ANA = 1;
constexpr PlayerId BETO = 2;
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
    Game game{"test", 2, town_with_center()};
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

    // Beto entra a la partida y se queda en la granja.
    void add_beto() { game.add_player(BETO); }

    // Ana completa el set de metales donando todo lo que pide.
    std::vector<TargetedEvent> complete_minerals() {
        game.add_item(ANA, Item(ItemType::COAL), 10);
        game.add_item(ANA, Item(ItemType::LAPIS_LAZULI), 7);
        game.add_item(ANA, Item(ItemType::SILVER), 5);
        game.add_item(ANA, Item(ItemType::GOLD), 3);
        centro.donate(ANA, "orbe_carbon 10");
        centro.donate(ANA, "orbe_lapislazuli 7");
        centro.donate(ANA, "orbe_plata 5");
        return centro.donate(ANA, "orbe_oro 3");
    }

    int gold(PlayerId id) { return game.get_player(id).get_gold_coins(); }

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

// --- Premios ---

// Al completar un set, todos reciben el premio, estén donde estén.
TEST(CommunityCenterHandlerTest, EveryoneGetsTheReward) {
    AtTheCenter t;
    t.add_beto();
    t.visit();
    const int ana_antes = t.gold(ANA);
    const int beto_antes = t.gold(BETO);
    const auto eventos = t.complete_minerals();
    EXPECT_EQ(t.gold(ANA), ana_antes + 500);
    EXPECT_EQ(t.gold(BETO), beto_antes + 500);
    EXPECT_TRUE(says(eventos, "Premio del set de metales"));
}

// Cada premio se entrega una sola vez.
TEST(CommunityCenterHandlerTest, RewardsAreGivenOnlyOnce) {
    AtTheCenter t;
    t.visit();
    t.complete_minerals();
    const int despues = t.gold(ANA);
    t.centro.greet(ANA, EDIFICIO);
    EXPECT_TRUE(t.centro.grant_pending(ANA).empty());
    EXPECT_EQ(t.gold(ANA), despues);
}

// Quien entra a la partida después recibe los premios de los sets ya completos.
TEST(CommunityCenterHandlerTest, LateJoinersGetTheRewards) {
    AtTheCenter t;
    t.visit();
    t.complete_minerals();
    t.add_beto();
    const int antes = t.gold(BETO);
    t.centro.grant_pending(BETO);
    EXPECT_EQ(t.gold(BETO), antes + 500);
}

// El premio de productos animales pone animales en la granja: los ven todos.
TEST(CommunityCenterHandlerTest, AnimalRewardAddsAnimalsToTheFarm) {
    AtTheCenter t;
    t.visit();
    t.game.add_item(ANA, Item(ItemType::MILK), 5);
    t.game.add_item(ANA, Item(ItemType::EGG), 10);
    t.centro.donate(ANA, "leche 5");
    const auto eventos = t.centro.donate(ANA, "huevo 10");
    EXPECT_EQ(t.game.get_farm().get_cow_count(), 1);
    EXPECT_EQ(t.game.get_farm().get_chicken_count(), 2);
    const bool animales_a_todos =
            std::any_of(eventos.begin(), eventos.end(), [](const TargetedEvent& e) {
                return !e.recipient.has_value() && std::holds_alternative<AnimalsEvent>(e.event);
            });
    EXPECT_TRUE(animales_a_todos);
}

// Con el inventario lleno, las semillas quedan pendientes hasta que haya lugar.
TEST(CommunityCenterHandlerTest, SeedsWaitForRoomInTheInventory) {
    AtTheCenter t;
    t.add_beto();
    // Beto con el inventario lleno: herramientas, cama y cuatro cosas más.
    for (const ItemType cosa: {ItemType::COAL, ItemType::EGG, ItemType::MILK, ItemType::SILVER}) {
        t.game.add_item(BETO, Item(cosa), 1);
    }
    t.visit();
    for (const ItemType cultivo:
         {ItemType::STRAWBERRY, ItemType::GREEN_ONION, ItemType::POTATO, ItemType::PUMPKIN}) {
        t.game.add_item(ANA, Item(cultivo, CropQuality::PERFECT), 3);
    }
    t.centro.donate(ANA, "frutilla 3");
    t.centro.donate(ANA, "cebolla 3");
    t.centro.donate(ANA, "papa 3");
    const auto eventos = t.centro.donate(ANA, "calabaza 3");
    EXPECT_TRUE(says(eventos, "inventario lleno"));
    EXPECT_FALSE(t.game.get_community_center().was_rewarded(CommunitySetType::CROPS, BETO));

    for (int slot = 5; slot < 9; ++slot) {
        t.game.remove_item(BETO, slot, 1);
    }
    t.centro.grant_pending(BETO);
    EXPECT_TRUE(t.game.get_community_center().was_rewarded(CommunitySetType::CROPS, BETO));
    EXPECT_EQ(t.game.get_inventory(BETO)[5].quantity, 5);  // Semillas.
}

// El set de dinero no da cosas: avisa el beneficio del mercado.
TEST(CommunityCenterHandlerTest, MoneyRewardIsTheMarketBonus) {
    AtTheCenter t;
    t.visit();
    t.game.get_player(ANA).add_gold_coins(10000);
    const auto eventos = t.centro.donate(ANA, "oro 10000");
    EXPECT_TRUE(says(eventos, "mitad de precio"));
}

// --- Estado de los sets ---

// Al tocar el edificio se ve qué falta de cada set, con los nombres de /donar.
TEST(CommunityCenterHandlerTest, TouchingShowsWhatEachSetNeeds) {
    AtTheCenter t;
    const auto eventos = *t.centro.greet(ANA, EDIFICIO);
    EXPECT_TRUE(says(eventos, "Cultivos (increíbles o perfectos): falta frutilla x3"));
    EXPECT_TRUE(says(eventos, "Metales: falta orbe_carbon x10, orbe_lapislazuli x7"));
    EXPECT_TRUE(says(eventos, "Productos animales: falta leche x5, huevo x10"));
    EXPECT_TRUE(says(eventos, "Pelea: falta vencer 3 esqueletos"));
    EXPECT_TRUE(says(eventos, "sobrevivir a una calavera sin daño"));
    EXPECT_TRUE(says(eventos, "Dinero: faltan 10.000 de oro"));
}

// Lo donado ya no aparece, y un set completo dice "completo".
TEST(CommunityCenterHandlerTest, StatusFollowsTheDonations) {
    AtTheCenter t;
    t.visit();
    t.game.add_item(ANA, Item(ItemType::EGG), 4);
    t.centro.donate(ANA, "huevo 4");
    t.complete_minerals();
    const auto eventos = *t.centro.greet(ANA, EDIFICIO);
    EXPECT_TRUE(says(eventos, "Productos animales: falta leche x5, huevo x6"));
    EXPECT_TRUE(says(eventos, "Metales: completo."));
}

// --- Set de pelea ---

// Cuando se cumplen las cuatro partes, se anuncia y todos reciben el premio.
TEST(CommunityCenterHandlerTest, CombatSetIsAnnouncedAndRewarded) {
    AtTheCenter t;
    CommunityCenter& centro = t.game.get_community_center();
    for (int sala = 1; sala <= 3; ++sala) {
        centro.register_skeleton_defeat(ANA, sala);
    }
    centro.register_vampire_defeat(ANA, 1, 10);
    centro.register_vampire_defeat(ANA, 1, 11);
    for (int orco = 0; orco < 4; ++orco) {
        centro.register_orc_defeat(ANA, 2, orco);
    }
    centro.enter_room(ANA, true);  // Una sala con calavera...
    centro.leave_room(ANA, true);  // ...de la que salió sin que le pegaran.

    const int vida_antes = t.game.get_status(ANA).max_health;
    const auto eventos = t.centro.announce_new_completions();
    EXPECT_TRUE(says(eventos, "¡Se completó el set de pelea"));
    EXPECT_GT(t.game.get_status(ANA).max_health, vida_antes);  // +25%
    EXPECT_TRUE(t.centro.announce_new_completions().empty());  // No se anuncia dos veces.
}

// Al salir de la mina se corta la cuenta de esqueletos de salas consecutivas.
TEST(CommunityCenterHandlerTest, LeavingTheMineResetsTheSkeletonCount) {
    AtTheCenter t;
    CommunityCenter& centro = t.game.get_community_center();
    centro.register_skeleton_defeat(ANA, 1);
    centro.register_skeleton_defeat(ANA, 2);
    t.centro.on_zone_changed(ANA, ZoneId{ZoneKind::CAVE, 1}, ZoneId{ZoneKind::TOWN});
    centro.register_skeleton_defeat(ANA, 3);  // Ya no es la tercera seguida.
    EXPECT_FALSE(centro.get_combat_status().skeletons);
}

// --- Fin del juego ---

// Al completarse el quinto set se avisa a todos que se terminó el juego, una sola vez.
TEST(CommunityCenterHandlerTest, CompletingEverySetEndsTheGame) {
    AtTheCenter t;
    t.visit();
    const auto termino = [](const std::vector<TargetedEvent>& eventos) {
        return std::any_of(eventos.begin(), eventos.end(), [](const TargetedEvent& e) {
            return !e.recipient.has_value() && std::holds_alternative<GameCompletedEvent>(e.event);
        });
    };
    // Metales, productos animales y cultivos, donando (los cultivos al final:
    // su premio, las semillas, ocupa el inventario).
    t.complete_minerals();
    t.game.add_item(ANA, Item(ItemType::MILK), 5);
    t.game.add_item(ANA, Item(ItemType::EGG), 10);
    t.centro.donate(ANA, "leche 5");
    t.centro.donate(ANA, "huevo 10");
    for (const ItemType cultivo:
         {ItemType::STRAWBERRY, ItemType::GREEN_ONION, ItemType::POTATO, ItemType::PUMPKIN}) {
        t.game.add_item(ANA, Item(cultivo, CropQuality::PERFECT), 3);
    }
    t.centro.donate(ANA, "frutilla 3");
    t.centro.donate(ANA, "cebolla 3");
    t.centro.donate(ANA, "papa 3");
    t.centro.donate(ANA, "calabaza 3");
    // Pelea.
    CommunityCenter& centro = t.game.get_community_center();
    for (int sala = 1; sala <= 3; ++sala) {
        centro.register_skeleton_defeat(ANA, sala);
    }
    centro.register_vampire_defeat(ANA, 1, 10);
    centro.register_vampire_defeat(ANA, 1, 11);
    for (int orco = 0; orco < 4; ++orco) {
        centro.register_orc_defeat(ANA, 2, orco);
    }
    centro.enter_room(ANA, true);
    centro.leave_room(ANA, true);
    EXPECT_FALSE(termino(t.centro.announce_new_completions()));  // Falta el dinero.

    // El último: dinero.
    t.game.get_player(ANA).add_gold_coins(10000);
    EXPECT_TRUE(termino(t.centro.donate(ANA, "oro 10000")));
    EXPECT_FALSE(termino(t.centro.announce_new_completions()));  // Una sola vez.
}

// El cheat desde el chat completa los sets como si se hubieran jugado: se
// anuncian, se reparten los premios y, con todos, se termina el juego.
TEST(CommunityCenterHandlerTest, CheatCompletesSetsLikePlaying) {
    AtTheCenter t;
    Market market{t.game};
    CheatHandler cheats{t.game};
    ChatHandler chat{market, cheats, t.centro};
    chat.add_player(ANA, "Ana");

    const int oro_antes = t.gold(ANA);
    const auto metales = chat.handle(ANA, "/cheat set metales");
    EXPECT_TRUE(says(metales, "¡Se completó el set de metales"));
    EXPECT_EQ(t.gold(ANA), oro_antes + 500);  // El premio.

    const auto todos = chat.handle(ANA, "/cheat set todos");
    const bool termino = std::any_of(todos.begin(), todos.end(), [](const TargetedEvent& e) {
        return std::holds_alternative<GameCompletedEvent>(e.event);
    });
    EXPECT_TRUE(termino);
    EXPECT_FALSE(says(todos, "set de metales"));  // Ya estaba anunciado.
}
