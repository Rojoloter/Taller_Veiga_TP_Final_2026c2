#include "conexion.h"

Conexion::Conexion(const char* host, const char* port):
        protocol(Socket(host, port)),
        sender(cola_send, protocol),
        receiver(cola_recv, protocol) {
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

bool Conexion::is_connected() const {
    return conectado;
}
