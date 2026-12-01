#include "server/handlers/chat_handler.h"

#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "common/messages/player_events.h"
#include "common/messages/types.h"
#include "tests/test_maps.h"

namespace {

struct TwoPlayerChat {
    Game game{"test", 2, test_map()};
    Market market{game};
    CheatHandler cheats{game};
    CommunityCenterHandler centro{game};
    ChatHandler chat{market, cheats, centro};
    TwoPlayerChat() {
        chat.add_player(1, "Santi");
        chat.add_player(2, "Pandamos");
    }
};

const ChatMessageEvent& message_of(const TargetedEvent& targeted) {
    return std::get<ChatMessageEvent>(targeted.event);
}

}  // namespace

// --- Mensajes públicos ---

TEST(ChatHandlerTest, PlainTextGoesToEveryone) {
    TwoPlayerChat c;
    const std::vector<TargetedEvent> events = c.chat.handle(1, "hola");
    ASSERT_EQ(events.size(), 1u);
    EXPECT_FALSE(events[0].recipient.has_value());
    EXPECT_EQ(message_of(events[0]).kind, ChatKind::PUBLIC);
    EXPECT_EQ(message_of(events[0]).from, "Santi");
    EXPECT_EQ(message_of(events[0]).text, "hola");
}

TEST(ChatHandlerTest, BlankMessagesAreIgnored) {
    TwoPlayerChat c;
    EXPECT_TRUE(c.chat.handle(1, "").empty());
    EXPECT_TRUE(c.chat.handle(1, "   ").empty());
}

TEST(ChatHandlerTest, LongMessagesAreCut) {
    TwoPlayerChat c;
    const std::vector<TargetedEvent> events = c.chat.handle(1, std::string(500, 'a'));
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(message_of(events[0]).text.size(), 200u);
}

TEST(ChatHandlerTest, PlayerWithoutNameGetsADefaultOne) {
    TwoPlayerChat c;
    c.chat.add_player(3, "");
    EXPECT_EQ(message_of(c.chat.handle(3, "hola")[0]).from, "Jugador 3");
}

// --- Mensajes privados ---

TEST(ChatHandlerTest, PrivateMessageGoesOnlyToTheRecipient) {
    TwoPlayerChat c;
    const std::vector<TargetedEvent> events = c.chat.handle(1, "@Pandamos vamos a las mazmorras?");
    ASSERT_EQ(events.size(), 2u);
    EXPECT_EQ(events[0].recipient, std::optional<PlayerId>(2));
    EXPECT_EQ(message_of(events[0]).kind, ChatKind::PRIVATE);
    EXPECT_EQ(message_of(events[0]).from, "Santi");
    EXPECT_EQ(message_of(events[0]).text, "@Pandamos vamos a las mazmorras?");
    // La copia para el que lo mandó, igual.
    EXPECT_EQ(events[1].recipient, std::optional<PlayerId>(1));
    EXPECT_EQ(message_of(events[1]).text, "@Pandamos vamos a las mazmorras?");
}

TEST(ChatHandlerTest, PrivateMessageToADisconnectedPlayer) {
    TwoPlayerChat c;
    const std::vector<TargetedEvent> events = c.chat.handle(1, "@Nadie hola");
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events[0].recipient, std::optional<PlayerId>(1));
    EXPECT_EQ(message_of(events[0]).kind, ChatKind::SYSTEM);
}

TEST(ChatHandlerTest, PrivateMessageWithoutTextShowsUsage) {
    TwoPlayerChat c;
    const std::vector<TargetedEvent> events = c.chat.handle(1, "@Pandamos");
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(message_of(events[0]).kind, ChatKind::SYSTEM);
}

TEST(ChatHandlerTest, PlayersWhoLeftCannotBeMessaged) {
    TwoPlayerChat c;
    c.chat.remove_player(2);
    const std::vector<TargetedEvent> events = c.chat.handle(1, "@Pandamos hola");
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events[0].recipient, std::optional<PlayerId>(1));
    EXPECT_EQ(message_of(events[0]).kind, ChatKind::SYSTEM);
}

// --- Comandos ---

TEST(ChatHandlerTest, UnknownCommandOnlyWarnsTheSender) {
    TwoPlayerChat c;
    const std::vector<TargetedEvent> events = c.chat.handle(2, "/volar");
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events[0].recipient, std::optional<PlayerId>(2));
    EXPECT_EQ(message_of(events[0]).kind, ChatKind::SYSTEM);
}

TEST(ChatHandlerTest, MarketCommandsGoToTheMarket) {
    TwoPlayerChat c;
    const std::vector<TargetedEvent> events = c.chat.handle(1, "/consultar_catalogo");
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(message_of(events[0]).kind, ChatKind::SYSTEM);
    EXPECT_NE(message_of(events[0]).text.find("comerciante"), std::string::npos);
}

TEST(ChatHandlerTest, CheatCommandsGoToTheCheatHandler) {
    TwoPlayerChat c;
    const std::vector<TargetedEvent> events = c.chat.handle(1, "/cheat");
    ASSERT_GT(events.size(), 1u);  // la lista, una línea por cheat
    EXPECT_EQ(message_of(events[0]).kind, ChatKind::SYSTEM);
    EXPECT_NE(message_of(events[1]).text.find("vida"), std::string::npos);
}
