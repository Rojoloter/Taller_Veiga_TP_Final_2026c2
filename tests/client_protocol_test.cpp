#include "client/client_protocol.h"

#include <stdexcept>
#include <variant>

#include <gtest/gtest.h>
#include <sys/socket.h>

#include "common/byte_io.h"
#include "common/message.h"
#include "common/socket.h"

/*
 * Tests del lobby de ClientProtocol. Del otro lado del socket no hay un
 * ServerProtocol sino un Socket crudo que lee y escribe con byte_io: así
 * los tests fijan el formato exacto de cada mensaje, que es el contrato
 * con el server.
 * */

namespace {

const char* kTestPort = "18104";

// Conecta un ClientProtocol con un Socket crudo del lado del server. No
// hacen falta hilos: connect() vuelve apenas el listener está en listen().
struct Connection {
    Socket listener;
    ClientProtocol client;
    Socket server;

    Connection():
            listener(kTestPort),
            client(Socket("localhost", kTestPort)),
            server(listener.accept()) {}
};

}  // namespace

TEST(ClientProtocolLobby, JoinIsSentAsCodeAndPlayerName) {
    Connection conn;

    conn.client.send_lobby_command(JoinCommand{"granja-a", "Pandamos"});

    EXPECT_EQ(recv_u8(conn.server), static_cast<uint8_t>(Operation::JOIN));
    EXPECT_EQ(recv_string(conn.server), "granja-a");
    EXPECT_EQ(recv_string(conn.server), "Pandamos");
}

TEST(ClientProtocolLobby, CreateIsSentAsGameNameAndPlayerName) {
    Connection conn;

    conn.client.send_lobby_command(CreateCommand{"Mi granja", "dipa"});

    EXPECT_EQ(recv_u8(conn.server), static_cast<uint8_t>(Operation::CREATE));
    EXPECT_EQ(recv_string(conn.server), "Mi granja");
    EXPECT_EQ(recv_string(conn.server), "dipa");
}

TEST(ClientProtocolLobby, ReceivesJoinedEvent) {
    Connection conn;

    send_u8(conn.server, static_cast<uint8_t>(Event::JOINED));
    send_u8(conn.server, 2);
    send_string(conn.server, "ABC123");

    const LobbyResponse response = conn.client.receive_lobby_response();
    const JoinedEvent* joined = std::get_if<JoinedEvent>(&response);
    ASSERT_NE(joined, nullptr);
    EXPECT_EQ(joined->id, 2);
    EXPECT_EQ(joined->inv_code, "ABC123");
}

TEST(ClientProtocolLobby, ReceivesLobbyErrorEvent) {
    Connection conn;

    send_u8(conn.server, static_cast<uint8_t>(Event::LOBBY_ERROR));
    send_string(conn.server, "La partida está llena");

    const LobbyResponse response = conn.client.receive_lobby_response();
    const LobbyErrorEvent* error = std::get_if<LobbyErrorEvent>(&response);
    ASSERT_NE(error, nullptr);
    EXPECT_EQ(error->reason, "La partida está llena");
}

// Durante el lobby solo se esperan JOINED o LOBBY_ERROR: cualquier otro
// evento es un error de protocolo.
TEST(ClientProtocolLobby, RejectsNonLobbyEvents) {
    Connection conn;

    send_u8(conn.server, static_cast<uint8_t>(Event::YOUR_ID));
    send_u8(conn.server, 1);

    EXPECT_THROW(conn.client.receive_lobby_response(), std::invalid_argument);
}

// Si el server corta la conexión mientras el cliente espera la respuesta,
// se informa ConnectionClosed (la interfaz puede avisar y volver al inicio).
TEST(ClientProtocolLobby, ThrowsIfServerClosesWhileWaitingResponse) {
    Connection conn;

    conn.server.shutdown(SHUT_RDWR);

    EXPECT_THROW(conn.client.receive_lobby_response(), ConnectionClosed);
}
