#include "server/match/match.h"

#include <chrono>
#include <thread>
#include <variant>

#include <gtest/gtest.h>

#include "common/map/map.h"
#include "common/messages/commands.h"
#include "common/messages/events.h"
#include "common/messages/types.h"
#include "server/server_error.h"
#include "tests/test_maps.h"

namespace {

constexpr auto POLL_INTERVAL = std::chrono::milliseconds(10);
constexpr int MAX_ATTEMPTS = 100;  // ~1 segundo en total

// Saca eventos de la cola hasta encontrar uno de tipo T que cumpla `pred`.
// Ignora los que no coinciden. Devuelve false si no aparece en ~1 segundo,
// así el test falla en lugar de quedar colgado.
template <typename T, typename Pred>
bool wait_for_event(Queue<ServerMessage>& queue, Pred pred) {
    ServerMessage msg;
    for (int i = 0; i < MAX_ATTEMPTS; ++i) {
        while (queue.try_pop(msg)) {
            const T* event = std::get_if<T>(&msg);
            if (event && pred(*event)) {
                return true;
            }
        }
        std::this_thread::sleep_for(POLL_INTERVAL);
    }
    return false;
}

// Peinados de ejemplo (ids del protocolo) para los jugadores de los tests.
constexpr HairstyleId PEINADO_1 = 1;
constexpr HairstyleId PEINADO_2 = 2;

}  // namespace

// El jugador nuevo conoce su id por add_player (el lobby se lo manda en el
// JoinedEvent) y después se ve a sí mismo entrar a la partida.
TEST(MatchTest, NewPlayerSeesItselfJoin) {
    Match match("CODE01", "test", 2, test_map());
    match.start();

    Queue<ServerMessage> events;
    JoinResult p1 = match.add_player(events, "Santi", PEINADO_1);

    EXPECT_TRUE(wait_for_event<PlayerJoinedEvent>(
            events, [&](const PlayerJoinedEvent& e) { return e.id == p1.id; }));

    match.stop();
    match.join();
}

// Al entrar, el jugador recibe la zona donde aparece (la granja del mapa).
TEST(MatchTest, NewPlayerReceivesItsZone) {
    Match match("CODE01", "test", 2, test_map());
    match.start();

    Queue<ServerMessage> events;
    match.add_player(events, "Santi", PEINADO_1);

    EXPECT_TRUE(wait_for_event<ZoneEvent>(events, [](const ZoneEvent& e) {
        return e.zone.get_kind() == ZoneKind::FARM && e.zone.count(ObjectType::CABIN) == 1;
    }));

    match.stop();
    match.join();
}

TEST(MatchTest, LateJoinerSeesPlayersAlreadyInTheMatch) {
    Match match("CODE01", "test", 2, test_map());
    match.start();

    Queue<ServerMessage> events1;
    Queue<ServerMessage> events2;
    JoinResult p1 = match.add_player(events1, "Santi", PEINADO_1);
    match.enable_multiplayer();
    match.add_player(events2, "Pandamos", PEINADO_2);

    EXPECT_TRUE(wait_for_event<PlayerJoinedEvent>(events2, [&](const PlayerJoinedEvent& e) {
        return e.id == p1.id && e.hairstyle == PEINADO_1;
    }));

    match.stop();
    match.join();
}

TEST(MatchTest, MoveIsBroadcastToAllPlayers) {
    Match match("CODE01", "test", 2, test_map());
    match.start();

    Queue<ServerMessage> events1;
    Queue<ServerMessage> events2;
    JoinResult p1 = match.add_player(events1, "Santi", PEINADO_1);
    match.enable_multiplayer();
    match.add_player(events2, "Pandamos", PEINADO_2);

    p1.command_queue.push(PlayerCommand{p1.id, MoveCommand{Direction::RIGHT}});

    auto moved_right = [&](const PlayerMovedEvent& e) {
        return e.id == p1.id && e.pos.x == SPAWN_X + 1 && e.pos.y == SPAWN_Y;
    };
    EXPECT_TRUE(wait_for_event<PlayerMovedEvent>(events1, moved_right));
    EXPECT_TRUE(wait_for_event<PlayerMovedEvent>(events2, moved_right));

    match.stop();
    match.join();
}

// El chat de punta a punta: el nombre que llegó en add_player es el que se
// muestra en el mensaje.
TEST(MatchTest, ChatReachesEveryPlayerWithTheSenderName) {
    Match match("CODE01", "test", 2, test_map());
    match.start();

    Queue<ServerMessage> events1;
    Queue<ServerMessage> events2;
    JoinResult p1 = match.add_player(events1, "Santi", PEINADO_1);
    match.enable_multiplayer();
    match.add_player(events2, "Pandamos", PEINADO_2);

    p1.command_queue.push(PlayerCommand{p1.id, ChatCommand{"Hola, gente!"}});

    auto from_santi = [](const ChatMessageEvent& e) {
        return e.kind == ChatKind::PUBLIC && e.from == "Santi" && e.text == "Hola, gente!";
    };
    EXPECT_TRUE(wait_for_event<ChatMessageEvent>(events1, from_santi));
    EXPECT_TRUE(wait_for_event<ChatMessageEvent>(events2, from_santi));

    match.stop();
    match.join();
}

// Un cheat que cambia de zona manda lo mismo que caminar hasta ahí: la zona
// nueva y lo que hay en ella al jugador, y su posición a todos.
TEST(MatchTest, CheatToGoDownTheCaveSendsTheNewZone) {
    Match match("CODE01", "test", 2, test_map());
    match.start();

    Queue<ServerMessage> events1;
    Queue<ServerMessage> events2;
    JoinResult p1 = match.add_player(events1, "Santi", PEINADO_1);
    match.enable_multiplayer();
    match.add_player(events2, "Pandamos", PEINADO_2);

    p1.command_queue.push(PlayerCommand{p1.id, ChatCommand{"/cheat bajar"}});

    const ZoneId cueva{ZoneKind::CAVE, 0};
    EXPECT_TRUE(wait_for_event<ZoneEvent>(
            events1, [](const ZoneEvent& e) { return e.zone.get_kind() == ZoneKind::CAVE; }));
    EXPECT_TRUE(wait_for_event<RocksEvent>(events1, [](const RocksEvent&) { return true; }));
    EXPECT_TRUE(wait_for_event<PlayerMovedEvent>(
            events2, [&](const PlayerMovedEvent& e) { return e.id == p1.id && e.zone == cueva; }));

    match.stop();
    match.join();
}

TEST(MatchTest, RemovedPlayerIsAnnouncedToTheOthers) {
    Match match("CODE01", "test", 2, test_map());
    match.start();

    Queue<ServerMessage> events1;
    Queue<ServerMessage> events2;
    JoinResult p1 = match.add_player(events1, "Santi", PEINADO_1);
    match.enable_multiplayer();
    match.add_player(events2, "Pandamos", PEINADO_2);

    match.remove_player(p1.id);

    EXPECT_TRUE(wait_for_event<PlayerLeftEvent>(
            events2, [&](const PlayerLeftEvent& e) { return e.id == p1.id; }));

    match.stop();
    match.join();
}

TEST(MatchTest, CannotJoinAFullMatch) {
    Match match("CODE01", "test", 2, test_map());

    Queue<ServerMessage> events1;
    Queue<ServerMessage> events2;
    Queue<ServerMessage> events3;
    match.add_player(events1, "Santi", PEINADO_1);
    match.enable_multiplayer();
    match.add_player(events2, "Pandamos", PEINADO_2);

    EXPECT_THROW(match.add_player(events3, "Otro", PEINADO_1), GameFullError);
}

// El que se va sigue siendo de la partida (se guarda con ella): su lugar queda
// para él, que puede volver con su nombre, y no para un personaje nuevo.
TEST(MatchTest, LeavingKeepsThePlaceForThatCharacter) {
    Match match("CODE01", "test", 2, test_map());

    Queue<ServerMessage> events1;
    Queue<ServerMessage> events2;
    Queue<ServerMessage> events3;
    JoinResult p1 = match.add_player(events1, "Santi", PEINADO_1);
    match.enable_multiplayer();
    match.add_player(events2, "Pandamos", PEINADO_2);
    match.remove_player(p1.id);

    EXPECT_THROW(match.add_player(events3, "Otro", PEINADO_1), GameFullError);
    EXPECT_EQ(match.add_player(events3, "Santi", PEINADO_1).id, p1.id);
}

TEST(MatchTest, IdsAreNotRepeatedAfterWrappingAround) {
    Match match("CODE01", "test", 2, test_map());

    Queue<ServerMessage> stays_events;
    const PlayerId stays = match.add_player(stays_events, "Santi", PEINADO_1).id;
    match.enable_multiplayer();
    for (int i = 0; i < 300; ++i) {
        Queue<ServerMessage> events;
        const PlayerId id = match.add_player(events, "Pandamos", PEINADO_2).id;
        EXPECT_NE(id, stays) << "vuelta " << i;
        match.remove_player(id);
    }
}

// Recién creada, nadie más puede unirse con el código: hay que abrirla.
TEST(MatchTest, NewCharactersNeedTheGameToBeMultiplayer) {
    Match match("CODE01", "test", 2, test_map());
    Queue<ServerMessage> events1;
    Queue<ServerMessage> events2;
    match.add_player(events1, "Santi", PEINADO_1);

    EXPECT_THROW(match.add_player(events2, "Pandamos", PEINADO_2), GameNotMultiplayerError);
    match.enable_multiplayer();
    EXPECT_NO_THROW(match.add_player(events2, "Pandamos", PEINADO_2));
}

// Aunque no sea multijugador, el que ya es de la partida puede volver.
TEST(MatchTest, OwnCharacterCanComeBackWithoutMultiplayer) {
    Match match("CODE01", "test", 2, test_map());
    Queue<ServerMessage> events1;
    Queue<ServerMessage> events2;
    const JoinResult santi = match.add_player(events1, "Santi", PEINADO_1);
    match.remove_player(santi.id);

    EXPECT_EQ(match.add_player(events2, "Santi", PEINADO_1).id, santi.id);
}

// Abrirla avisa a todos por el chat del sistema.
TEST(MatchTest, EnablingMultiplayerIsAnnounced) {
    Match match("CODE01", "test", 2, test_map());
    match.start();
    Queue<ServerMessage> events;
    match.add_player(events, "Santi", PEINADO_1);

    match.enable_multiplayer();

    EXPECT_TRUE(wait_for_event<ChatMessageEvent>(
            events, [](const ChatMessageEvent& e) { return e.kind == ChatKind::SYSTEM; }));

    match.stop();
    match.join();
}
