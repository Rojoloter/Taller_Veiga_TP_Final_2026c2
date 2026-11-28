#include "client/network/client_protocol.h"

#include <stdexcept>
#include <variant>

#include <gtest/gtest.h>
#include <sys/socket.h>

#include "common/map/map.h"
#include "common/messages/lobby.h"
#include "common/messages/opcodes.h"
#include "common/messages/types.h"
#include "common/network/byte_io.h"
#include "common/network/socket.h"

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

TEST(ClientProtocolLobby, JoinIsSentAsCodePlayerNameAndHairstyle) {
    Connection conn;

    conn.client.send_lobby_command(JoinCommand{"ABC123", "personaje1", 4});

    EXPECT_EQ(recv_u8(conn.server), static_cast<uint8_t>(Operation::JOIN));
    EXPECT_EQ(recv_string(conn.server), "ABC123");
    EXPECT_EQ(recv_string(conn.server), "personaje1");
    EXPECT_EQ(recv_u8(conn.server), 4);
}

TEST(ClientProtocolLobby, CreateIsSentAsGameNamePlayerNameAndHairstyle) {
    Connection conn;

    conn.client.send_lobby_command(CreateCommand{"Mi granja", "personaje2", 3, "castillo"});

    EXPECT_EQ(recv_u8(conn.server), static_cast<uint8_t>(Operation::CREATE));
    EXPECT_EQ(recv_string(conn.server), "Mi granja");
    EXPECT_EQ(recv_string(conn.server), "personaje2");
    EXPECT_EQ(recv_u8(conn.server), 3);
    EXPECT_EQ(recv_string(conn.server), "castillo");
}

TEST(ClientProtocolLobby, ReceivesJoinedEvent) {
    Connection conn;
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::JOINED)).put_u8(2).put_string("ABC123");
    send_message(conn.server, message);

    const LobbyResponse response = conn.client.receive_lobby_response();
    const JoinedEvent* joined = std::get_if<JoinedEvent>(&response);
    ASSERT_NE(joined, nullptr);
    EXPECT_EQ(joined->id, 2);
    EXPECT_EQ(joined->inv_code, "ABC123");
}

TEST(ClientProtocolLobby, ReceivesLobbyErrorEvent) {
    Connection conn;
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::LOBBY_ERROR)).put_string("La partida está llena");
    send_message(conn.server, message);

    const LobbyResponse response = conn.client.receive_lobby_response();
    const LobbyErrorEvent* error = std::get_if<LobbyErrorEvent>(&response);
    ASSERT_NE(error, nullptr);
    EXPECT_EQ(error->reason, "La partida está llena");
}

// Durante el lobby solo se esperan JOINED o LOBBY_ERROR: cualquier otro
// evento es un error de protocolo.
TEST(ClientProtocolLobby, RejectsNonLobbyEvents) {
    Connection conn;
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::PLAYER_LEFT)).put_u8(1);
    send_message(conn.server, message);

    EXPECT_THROW(conn.client.receive_lobby_response(), std::invalid_argument);
}

// Si el server corta la conexión mientras el cliente espera la respuesta,
// se informa ConnectionClosed (la interfaz puede avisar y volver al inicio).
TEST(ClientProtocolLobby, ThrowsIfServerClosesWhileWaitingResponse) {
    Connection conn;

    conn.server.shutdown(SHUT_RDWR);

    EXPECT_THROW(conn.client.receive_lobby_response(), ConnectionClosed);
}

// En FURNITURE solo pueden llegar muebles: otro objeto (una semilla) o un
// ItemType que no existe es un error del protocolo.
TEST(ClientProtocolGame, RejectsFurnitureThatIsNotAFurniture) {
    for (const uint8_t tipo: {static_cast<uint8_t>(ItemType::POTATO_SEED),
                              static_cast<uint8_t>(static_cast<uint8_t>(LAST_ITEM_TYPE) + 1)}) {
        Connection conn;
        Encoder message;
        message.put_u8(static_cast<uint8_t>(Event::FURNITURE))
                .put_u16(1)
                .put_u8(tipo)
                .put_i16(3)
                .put_i16(4)
                .put_u8(static_cast<uint8_t>(ZoneKind::FARM));
        send_message(conn.server, message);
        EXPECT_THROW(conn.client.receive_event_from_server(), std::invalid_argument) << +tipo;
    }
}
