#include "client/lobby/lobby.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <sys/socket.h>

#include "client/character/character.h"
#include "client/lobby/saved_games.h"
#include "client/network/client_protocol.h"
#include "common/messages/opcodes.h"
#include "common/messages/types.h"
#include "common/network/byte_io.h"
#include "common/network/socket.h"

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

void answer_joined(Socket& server, PlayerId id, const std::string& codigo) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::JOINED)).put_u8(id).put_string(codigo);
    send_message(server, message);
}

void answer_error(Socket& server, const std::string& motivo) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::LOBBY_ERROR)).put_string(motivo);
    send_message(server, message);
}

const Character PERSONAJE_1{"personaje1", Hairstyle::SPIKEY};
const Character PERSONAJE_2{"personaje2", Hairstyle::LONG};

}  // namespace

TEST(Lobby, CreateGameSendsCreateAndReturnsTheInviteCode) {
    Connection conn;
    Lobby lobby(conn.client);
    answer_joined(conn.server, 0, "ABC123");

    const LobbyResult resultado = lobby.create_game("Mi granja", PERSONAJE_2);

    EXPECT_TRUE(resultado.ok);
    EXPECT_EQ(resultado.mi_id, 0);
    EXPECT_EQ(resultado.codigo, "ABC123");

    // Lo que llegó al server es un CREATE con los dos nombres y el peinado.
    EXPECT_EQ(recv_u8(conn.server), static_cast<uint8_t>(Operation::CREATE));
    EXPECT_EQ(recv_string(conn.server), "Mi granja");
    EXPECT_EQ(recv_string(conn.server), "personaje2");
    EXPECT_EQ(recv_u8(conn.server), hairstyle_to_id(Hairstyle::LONG));
    EXPECT_EQ(recv_string(conn.server), "");  // Sin elegir mapa: el del server por defecto.
}

TEST(Lobby, CreateGameSendsTheChosenMap) {
    Connection conn;
    Lobby lobby(conn.client);
    answer_joined(conn.server, 0, "ABC123");

    EXPECT_TRUE(lobby.create_game("Mi granja", PERSONAJE_1, "default2").ok);

    EXPECT_EQ(recv_u8(conn.server), static_cast<uint8_t>(Operation::CREATE));
    recv_string(conn.server);
    recv_string(conn.server);
    recv_u8(conn.server);
    EXPECT_EQ(recv_string(conn.server), "default2");
}

TEST(Lobby, ListMapsAsksTheServerForItsMaps) {
    Connection conn;
    Lobby lobby(conn.client);
    Encoder respuesta;
    respuesta.put_u8(static_cast<uint8_t>(Event::MAPS))
            .put_u16(2)
            .put_string("default")
            .put_string("default2");
    send_message(conn.server, respuesta);

    const std::vector<std::string> mapas = lobby.list_maps();

    ASSERT_EQ(mapas.size(), 2u);
    EXPECT_EQ(mapas[0], "default");
    EXPECT_EQ(mapas[1], "default2");
    EXPECT_EQ(recv_u8(conn.server), static_cast<uint8_t>(Operation::LIST_MAPS));
}

// Si el server no tiene el mapa (por ejemplo, lo borraron), llega su error.
TEST(Lobby, MissingMapIsAnError) {
    Connection conn;
    Lobby lobby(conn.client);
    answer_error(conn.server, "Error: El mapa de la partida no es válido");

    const LobbyResult resultado = lobby.create_game("Mi granja", PERSONAJE_1, "borrado");

    EXPECT_FALSE(resultado.ok);
    EXPECT_EQ(resultado.error, "Error: El mapa de la partida no es válido");
}

TEST(Lobby, JoinGameSendsJoinAndReturnsThePlayerId) {
    Connection conn;
    Lobby lobby(conn.client);
    answer_joined(conn.server, 3, "ABC123");

    const LobbyResult resultado = lobby.join_game("ABC123", PERSONAJE_1);

    EXPECT_TRUE(resultado.ok);
    EXPECT_EQ(resultado.mi_id, 3);
    EXPECT_EQ(resultado.codigo, "ABC123");

    EXPECT_EQ(recv_u8(conn.server), static_cast<uint8_t>(Operation::JOIN));
    EXPECT_EQ(recv_string(conn.server), "ABC123");
    EXPECT_EQ(recv_string(conn.server), "personaje1");
    EXPECT_EQ(recv_u8(conn.server), hairstyle_to_id(Hairstyle::SPIKEY));
}

TEST(Lobby, ServerErrorIsReturnedWithItsReason) {
    Connection conn;
    Lobby lobby(conn.client);
    answer_error(conn.server, "No existe una partida con ese código");

    const LobbyResult resultado = lobby.join_game("XXXXXX", PERSONAJE_1);

    EXPECT_FALSE(resultado.ok);
    EXPECT_EQ(resultado.error, "No existe una partida con ese código");
}

// Después de un error se puede volver a intentar sobre la misma conexión.
TEST(Lobby, CanRetryAfterAnError) {
    Connection conn;
    Lobby lobby(conn.client);
    answer_error(conn.server, "La partida está llena");
    answer_joined(conn.server, 1, "OTRA01");

    EXPECT_FALSE(lobby.join_game("LLENA1", PERSONAJE_2).ok);
    const LobbyResult segundo = lobby.join_game("OTRA01", PERSONAJE_2);

    EXPECT_TRUE(segundo.ok);
    EXPECT_EQ(segundo.codigo, "OTRA01");
}

TEST(Lobby, ThrowsConnectionClosedIfTheServerLeaves) {
    Connection conn;
    Lobby lobby(conn.client);
    conn.server.shutdown(SHUT_RDWR);

    EXPECT_THROW(lobby.create_game("Mi granja", PERSONAJE_2), ConnectionClosed);
}

// --- Retomar partida ---

TEST(Lobby, ListSavedGamesAsksTheServerForThem) {
    Connection conn;
    Lobby lobby(conn.client);
    Encoder respuesta;
    respuesta.put_u8(static_cast<uint8_t>(Event::SAVED_GAMES))
            .put_u16(1)
            .put_string("ABC123")
            .put_string("Mi granja")
            .put_string("Santi")
            .put_u8(hairstyle_to_id(Hairstyle::LONG))
            .put_u8(1);
    send_message(conn.server, respuesta);

    const std::vector<SavedGame> partidas =
            to_saved_games(lobby.list_saved_games({{"ABC123", "Santi"}, {"BORRAD", "Yo"}}));

    // Al server le llegan las anotadas: código y personaje de cada una.
    EXPECT_EQ(recv_u8(conn.server), static_cast<uint8_t>(Operation::LIST_SAVED_GAMES));
    EXPECT_EQ(recv_u16(conn.server), 2);
    EXPECT_EQ(recv_string(conn.server), "ABC123");
    EXPECT_EQ(recv_string(conn.server), "Santi");
    EXPECT_EQ(recv_string(conn.server), "BORRAD");
    EXPECT_EQ(recv_string(conn.server), "Yo");
    ASSERT_EQ(partidas.size(), 1u);
    EXPECT_EQ(partidas[0].codigo, "ABC123");
    EXPECT_EQ(partidas[0].nombre_partida, "Mi granja");
    EXPECT_EQ(partidas[0].personaje.nombre, "Santi");
    EXPECT_EQ(partidas[0].personaje.peinado, Hairstyle::LONG);
    EXPECT_TRUE(partidas[0].multijugador);
}

// Si el server no pudo leer los guardados, llega su error (la conexión sigue).
TEST(Lobby, ListSavedGamesErrorIsReported) {
    Connection conn;
    Lobby lobby(conn.client);
    answer_error(conn.server, "No se pudieron listar las partidas guardadas");

    EXPECT_THROW(lobby.list_saved_games({{"ABC123", "Santi"}}), LobbyRefused);
}
