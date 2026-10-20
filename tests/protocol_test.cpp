#include "common/protocol.h"

#include <thread>

#include <gtest/gtest.h>

#include "common/byte_io.h"
#include "common/message.h"
#include "common/protocol.h"

namespace {

const char* kTestPort = "18098";

/*
 * `GameProtocol` no es la implementación final: es una demo mínima, solo
 * para estos tests, de cómo `ClientProtocol` (en client/) y
 * `ServerProtocol` (en server/) van a heredar de `Protocol` y usar
 * `byte_io.h` para armar/leer cada mensaje. En la versión real cada lado
 * va a tener solo los métodos que le corresponden (el cliente no necesita
 * "recibir un MOVE", el servidor no necesita "recibir un PLAYER_MOVED").
 * Acá están los dos juntos para poder testear la ida y la vuelta sobre el
 * mismo socket de loopback.
 * */
class GameProtocol: public Protocol {
public:
    using Protocol::Protocol;

    // --- Cliente -> Servidor ---

    void send_join() { send_u8(socket, static_cast<uint8_t>(Operation::JOIN)); }

    void send_move(Direction dir) {
        send_u8(socket, static_cast<uint8_t>(Operation::MOVE));
        send_u8(socket, static_cast<uint8_t>(dir));
    }

    // Lee el opcode del próximo comando. Devuelve `false` si el cliente
    // cerró la conexión en vez de mandar un comando nuevo.
    bool try_receive_operation(Operation& op) {
        uint8_t raw = 0;
        if (!try_recv_u8(socket, raw)) {
            return false;
        }
        op = static_cast<Operation>(raw);
        return true;
    }

    Direction receive_direction() { return static_cast<Direction>(recv_u8(socket)); }

    // --- Servidor -> Clientes (broadcast) ---

    void send_player_joined(const PlayerJoinedEvent& event) {
        send_u8(socket, static_cast<uint8_t>(Event::PLAYER_JOINED));
        send_u8(socket, event.id);
        send_i16(socket, event.pos.x);
        send_i16(socket, event.pos.y);
    }

    void send_player_moved(const PlayerMovedEvent& event) {
        send_u8(socket, static_cast<uint8_t>(Event::PLAYER_MOVED));
        send_u8(socket, event.id);
        send_i16(socket, event.pos.x);
        send_i16(socket, event.pos.y);
    }

    Event receive_event() { return static_cast<Event>(recv_u8(socket)); }

    PlayerJoinedEvent receive_player_joined() {
        PlayerJoinedEvent event{};
        event.id = recv_u8(socket);
        event.pos.x = recv_i16(socket);
        event.pos.y = recv_i16(socket);
        return event;
    }

    PlayerMovedEvent receive_player_moved() {
        PlayerMovedEvent event{};
        event.id = recv_u8(socket);
        event.pos.x = recv_i16(socket);
        event.pos.y = recv_i16(socket);
        return event;
    }
};

}  // namespace

// Simula la mitad "cliente manda comandos" del mini demo: un jugador se
// une y pide moverse a la derecha; del otro lado del socket (el server)
// se leen esos dos comandos tal cual se mandaron.
TEST(Protocol, ClientJoinAndMoveAreReceivedByServer) {
    Socket listener(kTestPort);

    std::thread client_thread([]() {
        GameProtocol client(Socket("localhost", kTestPort));
        client.send_join();
        client.send_move(Direction::RIGHT);
        // El destructor de `client` cierra el socket al salir del scope.
    });

    GameProtocol server(listener.accept());

    Operation op{};
    ASSERT_TRUE(server.try_receive_operation(op));
    EXPECT_EQ(op, Operation::JOIN);

    ASSERT_TRUE(server.try_receive_operation(op));
    EXPECT_EQ(op, Operation::MOVE);
    EXPECT_EQ(server.receive_direction(), Direction::RIGHT);

    // No hay más comandos: el cliente cerró la conexión.
    EXPECT_FALSE(server.try_receive_operation(op));

    client_thread.join();
}

// Simula la mitad "el servidor refleja el cambio a todos": arma un
// PLAYER_JOINED y un PLAYER_MOVED (como haría el game loop al procesar
// el JOIN/MOVE del test anterior) y verifica que, del otro lado, un
// cliente los recibe con los mismos valores.
TEST(Protocol, ServerBroadcastIsReflectedOnClient) {
    Socket listener(kTestPort);

    const PlayerJoinedEvent joined{1, Position{10, 20}};
    const PlayerMovedEvent moved{1, Position{11, 20}};

    std::thread server_thread([&]() {
        GameProtocol server(listener.accept());
        server.send_player_joined(joined);
        server.send_player_moved(moved);
    });

    GameProtocol client(Socket("localhost", kTestPort));

    ASSERT_EQ(client.receive_event(), Event::PLAYER_JOINED);
    const PlayerJoinedEvent received_joined = client.receive_player_joined();
    EXPECT_EQ(received_joined.id, joined.id);
    EXPECT_EQ(received_joined.pos.x, joined.pos.x);
    EXPECT_EQ(received_joined.pos.y, joined.pos.y);

    ASSERT_EQ(client.receive_event(), Event::PLAYER_MOVED);
    const PlayerMovedEvent received_moved = client.receive_player_moved();
    EXPECT_EQ(received_moved.id, moved.id);
    EXPECT_EQ(received_moved.pos.x, moved.pos.x);
    EXPECT_EQ(received_moved.pos.y, moved.pos.y);

    server_thread.join();
}
