#include <string>
#include <variant>

#include <gtest/gtest.h>
#include <sys/socket.h>

#include "common/messages/lobby.h"
#include "common/messages/opcodes.h"
#include "common/messages/types.h"
#include "common/network/byte_io.h"
#include "common/network/socket.h"
#include "server/server_error.h"
#include "server/network/server_protocol.h"

/*
 * Tests del lobby de ServerProtocol. Del otro lado hay un Socket crudo que
 * hace de cliente: así los tests fijan el formato exacto de cada mensaje,
 * que es el contrato con ClientProtocol.
 * */

namespace {

const char* kTestPort = "18106";

struct Connection {
    Socket listener;
    Socket client;
    ServerProtocol server;

    Connection(): listener(kTestPort), client("localhost", kTestPort), server(listener.accept()) {}
};

}  // namespace

TEST(ServerProtocolLobby, ReceivesCreate) {
    Connection conn;
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::CREATE))
            .put_string("Mi granja")
            .put_string("personaje2")
            .put_u8(3)
            .put_string("castillo");
    send_message(conn.client, message);

    LobbyCommand command;
    ASSERT_TRUE(conn.server.try_receive_lobby_command(command));
    const CreateCommand* create = std::get_if<CreateCommand>(&command);
    ASSERT_NE(create, nullptr);
    EXPECT_EQ(create->game_name, "Mi granja");
    EXPECT_EQ(create->player_name, "personaje2");
    EXPECT_EQ(create->hairstyle, 3);
    EXPECT_EQ(create->map_name, "castillo");
}

TEST(ServerProtocolLobby, ReceivesJoin) {
    Connection conn;
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::JOIN))
            .put_string("ABC123")
            .put_string("personaje1")
            .put_u8(4);
    send_message(conn.client, message);

    LobbyCommand command;
    ASSERT_TRUE(conn.server.try_receive_lobby_command(command));
    const JoinCommand* join = std::get_if<JoinCommand>(&command);
    ASSERT_NE(join, nullptr);
    EXPECT_EQ(join->inv_code, "ABC123");
    EXPECT_EQ(join->player_name, "personaje1");
    EXPECT_EQ(join->hairstyle, 4);
}

TEST(ServerProtocolLobby, SendsJoined) {
    Connection conn;
    conn.server.send_lobby_response(JoinedEvent{2, "ABC123"});

    EXPECT_EQ(recv_u8(conn.client), static_cast<uint8_t>(Event::JOINED));
    EXPECT_EQ(recv_u8(conn.client), 2);
    EXPECT_EQ(recv_string(conn.client), "ABC123");
}

TEST(ServerProtocolLobby, SendsLobbyError) {
    Connection conn;
    conn.server.send_lobby_response(LobbyErrorEvent{"La partida está llena"});

    EXPECT_EQ(recv_u8(conn.client), static_cast<uint8_t>(Event::LOBBY_ERROR));
    EXPECT_EQ(recv_string(conn.client), "La partida está llena");
}

// Si el cliente se va antes de mandar un comando, no es un error: devuelve false.
TEST(ServerProtocolLobby, ReturnsFalseIfClientLeaves) {
    Connection conn;
    conn.client.shutdown(SHUT_RDWR);

    LobbyCommand command;
    EXPECT_FALSE(conn.server.try_receive_lobby_command(command));
}

// En el lobby solo se aceptan CREATE y JOIN: un MOVE es un error de protocolo.
TEST(ServerProtocolLobby, RejectsGameOperations) {
    Connection conn;
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::MOVE))
            .put_u8(static_cast<uint8_t>(Direction::UP));
    send_message(conn.client, message);

    LobbyCommand command;
    EXPECT_THROW(conn.server.try_receive_lobby_command(command), InvalidOperationError);
}
