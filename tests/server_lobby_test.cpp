#include <string>
#include <variant>

#include <gtest/gtest.h>
#include <sys/socket.h>

#include "common/byte_io.h"
#include "common/message.h"
#include "common/socket.h"
#include "server/server_protocol.h"
#include "server/server_error.h"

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

    Connection():
            listener(kTestPort),
            client("localhost", kTestPort),
            server(listener.accept()) {}
};

}  // namespace

TEST(ServerProtocolLobby, ReceivesCreate) {
    Connection conn;
    send_u8(conn.client, static_cast<uint8_t>(Operation::CREATE));
    send_string(conn.client, "Mi granja");
    send_string(conn.client, "dipa");

    LobbyCommand command;
    ASSERT_TRUE(conn.server.try_receive_lobby_command(command));
    const CreateCommand* create = std::get_if<CreateCommand>(&command);
    ASSERT_NE(create, nullptr);
    EXPECT_EQ(create->game_name, "Mi granja");
    EXPECT_EQ(create->player_name, "dipa");
}

TEST(ServerProtocolLobby, ReceivesJoin) {
    Connection conn;
    send_u8(conn.client, static_cast<uint8_t>(Operation::JOIN));
    send_string(conn.client, "ABC123");
    send_string(conn.client, "Pandamos");

    LobbyCommand command;
    ASSERT_TRUE(conn.server.try_receive_lobby_command(command));
    const JoinCommand* join = std::get_if<JoinCommand>(&command);
    ASSERT_NE(join, nullptr);
    EXPECT_EQ(join->inv_code, "ABC123");
    EXPECT_EQ(join->player_name, "Pandamos");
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
    send_u8(conn.client, static_cast<uint8_t>(Operation::MOVE));
    send_u8(conn.client, static_cast<uint8_t>(Direction::UP));

    LobbyCommand command;
    EXPECT_THROW(conn.server.try_receive_lobby_command(command), InvalidOperationError);
}