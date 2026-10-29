#include "conexion.h"

Conexion::Conexion(ClientProtocol& protocol):
        protocol(protocol), sender(cola_send, protocol), receiver(cola_recv, protocol) {
    sender.start();
    receiver.start();
}

void Conexion::desconectar() {
    protocol.stop();
    sender.stop();
    receiver.stop();
}

Conexion::~Conexion() {
    desconectar();
    sender.join();
    receiver.join();
}

void Conexion::send(const ClientMessage& msg) {
    try {
        cola_send.push(msg);
    } catch (const ClosedQueue&) {
        // El ClientSender cerró la cola porque se cayó la conexión. El comando
        // ya no se puede entregar: se marca la conexión como perdida para que
        // termine el game loop.
        conectado = false;
    }
}

std::optional<ServerMessage> Conexion::try_pop_event() {
    ServerMessage msg;
    try {
        if (cola_recv.try_pop(msg))
            return msg;
    } catch (const ClosedQueue&) {
        conectado = false;
    }
    return std::nullopt;
}

bool Conexion::is_connected() const { return conectado; }
