#include <variant>

#include <gtest/gtest.h>

#include "client/client_protocol.h"
#include "common/message.h"
#include "common/socket.h"
#include "server/server_protocol.h"

/*
 * Ida y vuelta entre los ClientProtocol y ServerProtocol reales: lo que un
 * lado serializa, el otro lo lee tal cual.
 * */

namespace {

const char* kTestPort = "18098";

struct Connection {
    Socket listener;
    ClientProtocol client;
    ServerProtocol server;

    Connection():
            listener(kTestPort),
            client(Socket("localhost", kTestPort)),
            server(listener.accept()) {}
};

}  // namespace

TEST(Protocol, MoveCommandRoundTrip) {
    Connection conn;

    conn.client.send_command_to_server(MoveCommand{Direction::LEFT});

    const ClientMessage received = conn.server.receive_message_from_client();
    const MoveCommand* move = std::get_if<MoveCommand>(&received);
    ASSERT_NE(move, nullptr);
    EXPECT_EQ(move->dir, Direction::LEFT);
}

// Si el cliente se va entre mensajes, el server ve un cierre limpio.
TEST(Protocol, ServerSeesCleanCloseBetweenMessages) {
    Connection conn;
    conn.client.send_command_to_server(MoveCommand{Direction::UP});
    conn.client.stop();

    ClientMessage msg;
    ASSERT_TRUE(conn.server.try_receive_message(msg));
    EXPECT_FALSE(conn.server.try_receive_message(msg));
}

TEST(Protocol, GameEventsRoundTrip) {
    Connection conn;

    conn.server.send_event_to_client(PlayerJoinedEvent{1, Position{10, -20}, 5});
    conn.server.send_event_to_client(PlayerMovedEvent{1, Position{11, -20}});
    conn.server.send_event_to_client(PlayerLeftEvent{1});

    const ServerMessage first = conn.client.receive_event_from_server();
    const PlayerJoinedEvent* joined = std::get_if<PlayerJoinedEvent>(&first);
    ASSERT_NE(joined, nullptr);
    EXPECT_EQ(joined->id, 1);
    EXPECT_EQ(joined->pos.x, 10);
    EXPECT_EQ(joined->pos.y, -20);
    EXPECT_EQ(joined->hairstyle, 5);

    const ServerMessage second = conn.client.receive_event_from_server();
    const PlayerMovedEvent* moved = std::get_if<PlayerMovedEvent>(&second);
    ASSERT_NE(moved, nullptr);
    EXPECT_EQ(moved->id, 1);
    EXPECT_EQ(moved->pos.x, 11);
    EXPECT_EQ(moved->pos.y, -20);

    const ServerMessage third = conn.client.receive_event_from_server();
    const PlayerLeftEvent* left = std::get_if<PlayerLeftEvent>(&third);
    ASSERT_NE(left, nullptr);
    EXPECT_EQ(left->id, 1);
}

// El lobby de punta a punta: el CREATE llega al server, y el LOBBY_ERROR y
// el JOINED llegan al cliente.
TEST(Protocol, LobbyRoundTrip) {
    Connection conn;

    conn.client.send_lobby_command(CreateCommand{"Mi granja", "personaje2", 2});
    LobbyCommand command;
    ASSERT_TRUE(conn.server.try_receive_lobby_command(command));
    const CreateCommand* create = std::get_if<CreateCommand>(&command);
    ASSERT_NE(create, nullptr);
    EXPECT_EQ(create->game_name, "Mi granja");
    EXPECT_EQ(create->player_name, "personaje2");
    EXPECT_EQ(create->hairstyle, 2);

    conn.server.send_lobby_response(LobbyErrorEvent{"La partida está llena"});
    const LobbyResponse error_response = conn.client.receive_lobby_response();
    const LobbyErrorEvent* error = std::get_if<LobbyErrorEvent>(&error_response);
    ASSERT_NE(error, nullptr);
    EXPECT_EQ(error->reason, "La partida está llena");

    conn.server.send_lobby_response(JoinedEvent{0, "ABC123"});
    const LobbyResponse joined_response = conn.client.receive_lobby_response();
    const JoinedEvent* joined = std::get_if<JoinedEvent>(&joined_response);
    ASSERT_NE(joined, nullptr);
    EXPECT_EQ(joined->id, 0);
    EXPECT_EQ(joined->inv_code, "ABC123");
}
