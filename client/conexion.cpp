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
        // TODO: manejar que el loop de la ui se entere que se cerró la conexion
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
