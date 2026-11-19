#include "connection.h"

Connection::Connection(ClientProtocol& protocol):
        protocol(protocol), sender(cola_send, protocol), receiver(cola_recv, protocol) {
    sender.start();
    receiver.start();
}

void Connection::disconnect() {
    protocol.stop();
    sender.stop();
    receiver.stop();
}

Connection::~Connection() {
    disconnect();
    sender.join();
    receiver.join();
}

void Connection::send(const ClientMessage& msg) {
    try {
        cola_send.push(msg);
    } catch (const ClosedQueue&) {
        // El ClientSender cerró la cola porque se cayó la conexión. El comando
        // ya no se puede entregar: se marca la conexión como perdida para que
        // termine el game loop.
        conectado = false;
    }
}

std::optional<ServerMessage> Connection::try_pop_event() {
    ServerMessage msg;
    try {
        if (cola_recv.try_pop(msg)) {
            return msg;
        }
    } catch (const ClosedQueue&) {
        // El ClientReceiver cerró la cola: el server cerró la conexión.
        conectado = false;
    }
    return std::nullopt;
}

bool Connection::is_connected() const { return conectado; }
