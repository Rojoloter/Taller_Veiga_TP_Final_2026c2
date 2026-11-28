#include <chrono>
#include <optional>
#include <thread>
#include <variant>

#include <gtest/gtest.h>

#include "client/network/client_protocol.h"
#include "client/network/client_receiver.h"
#include "client/network/client_sender.h"
#include "common/map/map.h"
#include "common/messages/commands.h"
#include "common/messages/events.h"
#include "common/messages/types.h"
#include "common/network/socket.h"
#include "common/threads/queue.h"
#include "server/network/server_protocol.h"
#include "server/network/server_sender.h"

namespace {

// Un puerto por test: así ningún test depende de que el anterior haya
// liberado el suyo.
const char* kSenderDeliversPort = "18100";
const char* kReceiverReceivesPort = "18101";
const char* kReceiverClosesPort = "18102";
const char* kSenderEndsPort = "18103";

}  // namespace

// El ClientSender saca un comando de su cola y lo manda por el socket; del
// otro lado el ServerProtocol lo lee tal cual.
TEST(CommThreads, ClientSenderDeliversCommandsToServer) {
    Socket listener(kSenderDeliversPort);
    ClientProtocol client(Socket("localhost", kSenderDeliversPort));
    ServerProtocol server(listener.accept());

    Queue<ClientMessage> outgoing;
    ClientSender sender(outgoing, client);
    sender.start();

    outgoing.push(MoveCommand{Direction::RIGHT});

    const ClientMessage received = server.receive_message_from_client();
    const MoveCommand* move = std::get_if<MoveCommand>(&received);
    ASSERT_NE(move, nullptr);
    EXPECT_EQ(move->dir, Direction::RIGHT);

    // stop() cierra la cola y despierta el pop() bloqueado.
    sender.stop();
    sender.join();
}

// El ClientReceiver lee eventos del socket y los pone en su cola, en orden.
TEST(CommThreads, ClientReceiverReceivesEventsFromServer) {
    Socket listener(kReceiverReceivesPort);
    ClientProtocol client(Socket("localhost", kReceiverReceivesPort));
    ServerProtocol server(listener.accept());

    Queue<ServerMessage> incoming;
    ClientReceiver receiver(incoming, client);
    receiver.start();

    server.send_event_to_client(PlayerJoinedEvent{3, Position{0, 0}, ZoneId{ZoneKind::FARM}, 0});
    server.send_event_to_client(PlayerMovedEvent{3, Position{4, 5}, ZoneId{ZoneKind::FARM}});

    const ServerMessage first = incoming.pop();
    const PlayerJoinedEvent* joined = std::get_if<PlayerJoinedEvent>(&first);
    ASSERT_NE(joined, nullptr);
    EXPECT_EQ(joined->id, 3);

    const ServerMessage second = incoming.pop();
    const PlayerMovedEvent* moved = std::get_if<PlayerMovedEvent>(&second);
    ASSERT_NE(moved, nullptr);
    EXPECT_EQ(moved->id, 3);
    EXPECT_EQ(moved->pos.x, 4);
    EXPECT_EQ(moved->pos.y, 5);

    // El Receiver se despierta con el shutdown del socket.
    client.stop();
    receiver.join();
}

// Si el server corta la conexión, el ClientReceiver termina solo y cierra su
// cola: así la interfaz se entera por ClosedQueue.
TEST(CommThreads, ClientReceiverClosesItsQueueWhenServerLeaves) {
    Socket listener(kReceiverClosesPort);
    ClientProtocol client(Socket("localhost", kReceiverClosesPort));
    ServerProtocol server(listener.accept());

    Queue<ServerMessage> incoming;
    ClientReceiver receiver(incoming, client);
    receiver.start();

    server.stop();
    receiver.join();

    EXPECT_THROW(incoming.pop(), ClosedQueue);
}

// Si el cliente ya no está, el ServerSender falla al enviar, termina solo y
// cierra su cola: el Match se entera por ClosedQueue y deja de encolarle.
TEST(CommThreads, ServerSenderEndsWhenPeerIsGone) {
    Socket listener(kSenderEndsPort);
    std::optional<ClientProtocol> client;
    client.emplace(Socket("localhost", kSenderEndsPort));
    ServerProtocol server(listener.accept());

    Queue<ServerMessage> events;
    ServerSender sender(events, server);
    sender.start();

    // Destruir el protocolo del cliente cierra el socket: el próximo envío
    // del server recibe un RST y el siguiente falla.
    client.reset();

    // El primer envío puede "salir bien" (queda en el buffer del kernel);
    // seguimos encolando hasta que la cola se cierre. Con un límite, para
    // que el test falle en vez de quedar colgado.
    bool closed = false;
    for (int i = 0; i < 200 && !closed; ++i) {
        try {
            events.push(PlayerLeftEvent{1});
        } catch (const ClosedQueue&) {
            closed = true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    EXPECT_TRUE(closed);

    sender.join();
}
