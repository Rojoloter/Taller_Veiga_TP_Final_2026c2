#include "client/hud/chat/chat_box.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "common/messages/player_events.h"

// --- Escribir ---

TEST(ChatBox, StartsClosedAndEmpty) {
    const ChatBox chat;
    EXPECT_FALSE(chat.is_open());
    EXPECT_EQ(chat.get_text(), "");
}

TEST(ChatBox, SubmitReturnsWhatWasTypedAndCloses) {
    ChatBox chat;
    chat.open();
    chat.type("hola ");
    chat.type("a todos");

    EXPECT_EQ(chat.submit(), "hola a todos");
    EXPECT_FALSE(chat.is_open());
    EXPECT_EQ(chat.get_text(), "");
}

// Un mensaje vacío o solo con espacios no se manda.
TEST(ChatBox, BlankMessagesAreNotSent) {
    ChatBox chat;
    chat.open();
    EXPECT_EQ(chat.submit(), std::nullopt);
    chat.open();
    chat.type("   ");
    EXPECT_EQ(chat.submit(), std::nullopt);
}

// Cerrar (ESC) descarta lo escrito.
TEST(ChatBox, CloseDiscardsTheText) {
    ChatBox chat;
    chat.open();
    chat.type("no lo mando");
    chat.close();
    chat.open();
    EXPECT_EQ(chat.get_text(), "");
}

// Borrar saca un caracter entero, aunque ocupe más de un byte (ñ, tildes).
TEST(ChatBox, EraseRemovesWholeCharacters) {
    ChatBox chat;
    chat.open();
    chat.type("año");
    chat.erase();
    EXPECT_EQ(chat.get_text(), "añ");
    chat.erase();
    EXPECT_EQ(chat.get_text(), "a");
    chat.erase();
    chat.erase();  // Con la caja vacía no pasa nada.
    EXPECT_EQ(chat.get_text(), "");
}

TEST(ChatBox, TextCannotBeLongerThanTheMaximum) {
    ChatBox chat;
    chat.open();
    chat.type(std::string(ChatBox::MAX_LARGO - 1, 'a'));
    chat.type("bc");  // No entra entero: se ignora.
    EXPECT_EQ(chat.get_text().size(), ChatBox::MAX_LARGO - 1);
    chat.type("b");
    EXPECT_EQ(chat.get_text().size(), ChatBox::MAX_LARGO);
}

// --- Mensajes visibles ---

TEST(ChatBox, NewMessagesAreVisibleForAWhile) {
    ChatBox chat;
    chat.sync(1, 1000);
    EXPECT_EQ(chat.visible_messages(1000), std::vector<size_t>{0});
    EXPECT_EQ(chat.visible_messages(1000 + ChatBox::DURACION_MENSAJE_MS - 1),
              std::vector<size_t>{0});
    EXPECT_TRUE(chat.visible_messages(1000 + ChatBox::DURACION_MENSAJE_MS).empty());
}

// Con el chat abierto se ven los últimos mensajes, aunque sean viejos.
TEST(ChatBox, OpenChatShowsTheLastMessages) {
    ChatBox chat;
    chat.sync(ChatBox::MENSAJES_VISIBLES + 2, 0);
    chat.open();

    const std::vector<size_t> visibles = chat.visible_messages(100000);
    ASSERT_EQ(visibles.size(), ChatBox::MENSAJES_VISIBLES);
    EXPECT_EQ(visibles.front(), 2u);
    EXPECT_EQ(visibles.back(), ChatBox::MENSAJES_VISIBLES + 1);
}

// Cada mensaje recuerda cuándo llegó: los viejos se van, los nuevos se ven.
TEST(ChatBox, EachMessageFadesOnItsOwn) {
    ChatBox chat;
    chat.sync(1, 0);
    chat.sync(2, 5000);
    EXPECT_EQ(chat.visible_messages(ChatBox::DURACION_MENSAJE_MS), std::vector<size_t>{1});
}

// --- Formato ---

TEST(ChatBox, FormatDependsOnTheKindOfMessage) {
    EXPECT_EQ(ChatBox::format({ChatKind::PUBLIC, "personaje1", "hola"}), "personaje1: hola");
    EXPECT_EQ(ChatBox::format({ChatKind::PRIVATE, "personaje1", "@personaje2 vamos?"}),
              "[privado] personaje1: @personaje2 vamos?");
    EXPECT_EQ(ChatBox::format({ChatKind::MERCHANT, "Pierre", "Bienvenido"}), "Pierre: Bienvenido");
    EXPECT_EQ(ChatBox::format({ChatKind::SYSTEM, "", "personaje2 no está conectado"}),
              "personaje2 no está conectado");
}

// --- Historial (flechas) ---

namespace {
void send(ChatBox& chat, const std::string& texto) {
    chat.open();
    chat.type(texto);
    chat.submit();
}
}  // namespace

// ↑ trae lo último que mandé, y cada vez uno más viejo (en el más viejo se queda).
TEST(ChatBox, UpBringsBackWhatWasSent) {
    ChatBox chat;
    send(chat, "/cheat bajar");
    send(chat, "hola");
    chat.open();

    chat.previous();
    EXPECT_EQ(chat.get_text(), "hola");
    chat.previous();
    EXPECT_EQ(chat.get_text(), "/cheat bajar");
    chat.previous();
    EXPECT_EQ(chat.get_text(), "/cheat bajar");
}

// ↓ vuelve hacia los más nuevos y, pasando el último, a lo que estaba escribiendo.
TEST(ChatBox, DownGoesBackToWhatIWasTyping) {
    ChatBox chat;
    send(chat, "uno");
    send(chat, "dos");
    chat.open();
    chat.type("a medias");

    chat.previous();
    chat.previous();
    chat.next();
    EXPECT_EQ(chat.get_text(), "dos");
    chat.next();
    EXPECT_EQ(chat.get_text(), "a medias");
    chat.next();  // Ya está en lo mío: no hace nada.
    EXPECT_EQ(chat.get_text(), "a medias");
}

// Lo traído se puede editar y mandar: se agrega como uno nuevo.
TEST(ChatBox, RecalledMessageCanBeEditedAndSent) {
    ChatBox chat;
    send(chat, "/comprar papa 1");
    chat.open();
    chat.previous();
    chat.erase();
    chat.type("5");

    EXPECT_EQ(chat.submit(), "/comprar papa 5");
    chat.open();
    chat.previous();
    EXPECT_EQ(chat.get_text(), "/comprar papa 5");
    chat.previous();
    EXPECT_EQ(chat.get_text(), "/comprar papa 1");
}

// Mandar lo mismo varias veces seguidas ocupa un solo lugar.
TEST(ChatBox, RepeatedMessagesAreKeptOnce) {
    ChatBox chat;
    send(chat, "/cheat bajar");
    send(chat, "/cheat bajar");
    send(chat, "/cheat bajar");
    chat.open();
    chat.type("algo");

    chat.previous();
    chat.previous();  // No hay otro más viejo.
    chat.next();
    EXPECT_EQ(chat.get_text(), "algo");
}

// Al cerrar, la próxima ↑ vuelve a empezar desde el último.
TEST(ChatBox, ClosingStartsTheHistoryAgain) {
    ChatBox chat;
    send(chat, "uno");
    send(chat, "dos");
    chat.open();
    chat.previous();
    chat.previous();
    chat.close();

    chat.open();
    chat.previous();
    EXPECT_EQ(chat.get_text(), "dos");
}

// Sin nada mandado, las flechas no hacen nada; los vacíos no se guardan.
TEST(ChatBox, EmptyHistoryDoesNothing) {
    ChatBox chat;
    send(chat, "   ");
    chat.open();
    chat.type("hola");
    chat.previous();
    EXPECT_EQ(chat.get_text(), "hola");
}

// Recuerda los últimos MAX_HISTORIAL: los más viejos se olvidan.
TEST(ChatBox, HistoryIsLimited) {
    ChatBox chat;
    for (size_t i = 0; i < ChatBox::MAX_HISTORIAL + 5; ++i) {
        send(chat, "mensaje " + std::to_string(i));
    }
    chat.open();
    for (size_t i = 0; i < ChatBox::MAX_HISTORIAL + 5; ++i) {
        chat.previous();
    }
    EXPECT_EQ(chat.get_text(), "mensaje 5");
}
