#include "client/lobby.h"

#include <gtest/gtest.h>
#include <sys/socket.h>

#include "client/client_protocol.h"
#include "common/byte_io.h"
#include "common/message.h"
#include "common/socket.h"

/*
 * Tests de Lobby. Del otro lado hay un Socket crudo que hace de server.
 * Como el lobby es sincrónico (manda y espera), el "server" deja escrita
 * la respuesta antes de que el cliente la pida: queda en el buffer del
 * socket y no hacen falta hilos.
 * */

namespace {

const char* kTestPort = "18105";

struct Connection {
    Socket listener;
    ClientProtocol client;
    Socket server;

    Connection():
            listener(kTestPort),
            client(Socket("localhost", kTestPort)),
            server(listener.accept()) {}
};

void responder_joined(Socket& server, PlayerId id, const std::string& codigo) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::JOINED)).put_u8(id).put_string(codigo);
    send_message(server, message);
}

void responder_error(Socket& server, const std::string& motivo) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::LOBBY_ERROR)).put_string(motivo);
    send_message(server, message);
}

}  // namespace

TEST(Lobby, CrearPartidaMandaCreateYDevuelveElCodigo) {
    Connection conn;
    Lobby lobby(conn.client);
    responder_joined(conn.server, 0, "ABC123");

    const ResultadoLobby resultado = lobby.crear_partida("Mi granja", "dipa");

    EXPECT_TRUE(resultado.ok);
    EXPECT_EQ(resultado.mi_id, 0);
    EXPECT_EQ(resultado.codigo, "ABC123");

    // Lo que llegó al server es un CREATE con los dos nombres.
    EXPECT_EQ(recv_u8(conn.server), static_cast<uint8_t>(Operation::CREATE));
    EXPECT_EQ(recv_string(conn.server), "Mi granja");
    EXPECT_EQ(recv_string(conn.server), "dipa");
}

TEST(Lobby, UnirseMandaJoinYDevuelveElId) {
    Connection conn;
    Lobby lobby(conn.client);
    responder_joined(conn.server, 3, "ABC123");

    const ResultadoLobby resultado = lobby.unirse("ABC123", "Pandamos");

    EXPECT_TRUE(resultado.ok);
    EXPECT_EQ(resultado.mi_id, 3);
    EXPECT_EQ(resultado.codigo, "ABC123");

    EXPECT_EQ(recv_u8(conn.server), static_cast<uint8_t>(Operation::JOIN));
    EXPECT_EQ(recv_string(conn.server), "ABC123");
    EXPECT_EQ(recv_string(conn.server), "Pandamos");
}

TEST(Lobby, UnErrorDelServerSeDevuelveConSuMotivo) {
    Connection conn;
    Lobby lobby(conn.client);
    responder_error(conn.server, "No existe una partida con ese código");

    const ResultadoLobby resultado = lobby.unirse("XXXXXX", "Pandamos");

    EXPECT_FALSE(resultado.ok);
    EXPECT_EQ(resultado.error, "No existe una partida con ese código");
}

// Después de un error se puede volver a intentar sobre la misma conexión.
TEST(Lobby, SePuedeReintentarDespuesDeUnError) {
    Connection conn;
    Lobby lobby(conn.client);
    responder_error(conn.server, "La partida está llena");
    responder_joined(conn.server, 1, "OTRA01");

    EXPECT_FALSE(lobby.unirse("LLENA1", "dipa").ok);
    const ResultadoLobby segundo = lobby.unirse("OTRA01", "dipa");

    EXPECT_TRUE(segundo.ok);
    EXPECT_EQ(segundo.codigo, "OTRA01");
}

TEST(Lobby, SiElServerSeVaLanzaConnectionClosed) {
    Connection conn;
    Lobby lobby(conn.client);
    conn.server.shutdown(SHUT_RDWR);

    EXPECT_THROW(lobby.crear_partida("Mi granja", "dipa"), ConnectionClosed);
}
