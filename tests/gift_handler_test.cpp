#include "server/handlers/gift_handler.h"

#include <algorithm>
#include <numeric>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "common/messages/player_events.h"
#include "common/messages/types.h"
#include "server/game_logic/inventory/item.h"
#include "tests/test_maps.h"

namespace {

constexpr PlayerId ANA = 1;
constexpr PlayerId BETO = 2;
constexpr uint8_t SHOVEL_SLOT = 2;
constexpr uint8_t GIFT_SLOT = 5;  // El primer slot libre (después de herramientas y cama).

// Dos jugadores recién entrados: aparecen en la misma baldosa, así que están al lado.
struct TwoPlayers {
    Game game{"test", 2, test_map()};
    GiftHandler gifts{game};
    TwoPlayers() {
        game.add_player(ANA);
        game.add_player(BETO);
        gifts.add_player(ANA, "Ana");
        gifts.add_player(BETO, "Beto");
        game.add_item(ANA, Item(ItemType::EGG), 3);
    }
};

int count_of(const Inventory& inventario, ItemType objeto) {
    return std::accumulate(inventario.begin(), inventario.end(), 0,
                           [objeto](int total, const InventorySlot& slot) {
                               return slot.item == objeto ? total + slot.quantity : total;
                           });
}

// Los avisos del chat que le llegaron a un jugador.
std::vector<std::string> notices_for(const std::vector<TargetedEvent>& eventos, PlayerId id) {
    std::vector<std::string> textos;
    for (const TargetedEvent& evento: eventos) {
        const auto* chat = std::get_if<ChatMessageEvent>(&evento.event);
        if (chat && evento.recipient == std::optional<PlayerId>(id)) {
            textos.push_back(chat->text);
        }
    }
    return textos;
}

bool contains(const std::vector<std::string>& textos, const std::string& parte) {
    return std::any_of(textos.begin(), textos.end(), [&parte](const std::string& texto) {
        return texto.find(parte) != std::string::npos;
    });
}

}  // namespace

// Al que recibe le llega el cartel con lo que le regalan; al que regala, un aviso.
TEST(GiftHandlerTest, OfferReachesTheReceiver) {
    TwoPlayers t;
    const auto eventos = t.gifts.offer(ANA, {GIFT_SLOT, BETO, 3});

    const auto cartel = std::find_if(eventos.begin(), eventos.end(), [](const TargetedEvent& e) {
        return std::holds_alternative<GiftOfferedEvent>(e.event);
    });
    ASSERT_NE(cartel, eventos.end());
    EXPECT_EQ(cartel->recipient, std::optional<PlayerId>(BETO));
    const auto& regalo = std::get<GiftOfferedEvent>(cartel->event);
    EXPECT_EQ(regalo.from, ANA);
    EXPECT_EQ(regalo.from_name, "Ana");
    EXPECT_EQ(regalo.item, ItemType::EGG);
    EXPECT_EQ(regalo.quantity, 3);
    EXPECT_TRUE(contains(notices_for(eventos, ANA), "Beto"));
    // Hasta que acepte, nada se mueve.
    EXPECT_EQ(count_of(t.game.get_inventory(ANA), ItemType::EGG), 3);
}

TEST(GiftHandlerTest, AcceptingMovesTheItems) {
    TwoPlayers t;
    t.gifts.offer(ANA, {GIFT_SLOT, BETO, 3});
    const auto eventos = t.gifts.answer(BETO, {true});

    EXPECT_EQ(count_of(t.game.get_inventory(ANA), ItemType::EGG), 0);
    EXPECT_EQ(count_of(t.game.get_inventory(BETO), ItemType::EGG), 3);
    EXPECT_TRUE(contains(notices_for(eventos, ANA), "aceptó"));
    EXPECT_TRUE(contains(notices_for(eventos, BETO), "Recibiste"));
    // Los dos ven su inventario nuevo.
    const int inventarios = static_cast<int>(
            std::count_if(eventos.begin(), eventos.end(), [](const TargetedEvent& e) {
                return std::holds_alternative<InventoryUpdatedEvent>(e.event);
            }));
    EXPECT_EQ(inventarios, 2);
}

TEST(GiftHandlerTest, RejectingKeepsTheItems) {
    TwoPlayers t;
    t.gifts.offer(ANA, {GIFT_SLOT, BETO, 3});
    const auto eventos = t.gifts.answer(BETO, {false});

    EXPECT_EQ(count_of(t.game.get_inventory(ANA), ItemType::EGG), 3);
    EXPECT_EQ(count_of(t.game.get_inventory(BETO), ItemType::EGG), 0);
    EXPECT_TRUE(contains(notices_for(eventos, ANA), "rechazó"));
}

// Se puede regalar una parte del casillero.
TEST(GiftHandlerTest, PartOfAStackCanBeGiven) {
    TwoPlayers t;
    t.gifts.offer(ANA, {GIFT_SLOT, BETO, 1});
    t.gifts.answer(BETO, {true});
    EXPECT_EQ(count_of(t.game.get_inventory(ANA), ItemType::EGG), 2);
    EXPECT_EQ(count_of(t.game.get_inventory(BETO), ItemType::EGG), 1);
}

// Las herramientas no se regalan: el que intenta recibe un aviso y al otro no le llega nada.
TEST(GiftHandlerTest, ToolsCannotBeGiven) {
    TwoPlayers t;
    const auto eventos = t.gifts.offer(ANA, {SHOVEL_SLOT, BETO, 1});
    ASSERT_EQ(eventos.size(), 1u);
    EXPECT_TRUE(contains(notices_for(eventos, ANA), "no se pueden regalar"));
}

TEST(GiftHandlerTest, ReceiverMustBeNextToTheSender) {
    TwoPlayers t;
    t.game.move_player(BETO, Direction::RIGHT);
    t.game.move_player(BETO, Direction::RIGHT);
    const auto eventos = t.gifts.offer(ANA, {GIFT_SLOT, BETO, 3});
    EXPECT_TRUE(contains(notices_for(eventos, ANA), "Acercate"));
}

// Un regalo esperando respuesta a la vez: ni Ana puede ofrecer otro, ni Beto recibir otro.
TEST(GiftHandlerTest, OnlyOnePendingGift) {
    TwoPlayers t;
    t.gifts.offer(ANA, {GIFT_SLOT, BETO, 1});
    const auto otra = t.gifts.offer(ANA, {GIFT_SLOT, BETO, 1});
    ASSERT_EQ(otra.size(), 1u);
    EXPECT_FALSE(std::holds_alternative<GiftOfferedEvent>(otra[0].event));
}

TEST(GiftHandlerTest, AnsweringWithoutAGiftOnlyNotifies) {
    TwoPlayers t;
    const auto eventos = t.gifts.answer(BETO, {true});
    ASSERT_EQ(eventos.size(), 1u);
    EXPECT_EQ(eventos[0].recipient, std::optional<PlayerId>(BETO));
}

// Si Ana usa lo que regalaba antes de que Beto acepte, el regalo se cancela.
TEST(GiftHandlerTest, GiftIsCancelledIfTheItemIsGone) {
    TwoPlayers t;
    t.gifts.offer(ANA, {GIFT_SLOT, BETO, 3});
    t.game.remove_item(ANA, GIFT_SLOT, 3);
    const auto eventos = t.gifts.answer(BETO, {true});
    EXPECT_EQ(count_of(t.game.get_inventory(BETO), ItemType::EGG), 0);
    EXPECT_TRUE(contains(notices_for(eventos, ANA), "se canceló"));
}

// Si Ana se va con el regalo pendiente, a Beto se le cierra el cartel.
TEST(GiftHandlerTest, SenderLeavingClosesTheOffer) {
    TwoPlayers t;
    t.gifts.offer(ANA, {GIFT_SLOT, BETO, 3});
    const auto eventos = t.gifts.remove_player(ANA);
    const bool cierra = std::any_of(eventos.begin(), eventos.end(), [](const TargetedEvent& e) {
        return e.recipient == std::optional<PlayerId>(BETO) &&
               std::holds_alternative<GiftClosedEvent>(e.event);
    });
    EXPECT_TRUE(cierra);
    // Y ya no hay nada para responder.
    EXPECT_EQ(t.gifts.answer(BETO, {true}).size(), 1u);
}

// Si Beto se va, a Ana le avisan que su regalo se canceló.
TEST(GiftHandlerTest, ReceiverLeavingCancelsTheOffer) {
    TwoPlayers t;
    t.gifts.offer(ANA, {GIFT_SLOT, BETO, 3});
    const auto eventos = t.gifts.remove_player(BETO);
    EXPECT_TRUE(contains(notices_for(eventos, ANA), "se canceló"));
}
