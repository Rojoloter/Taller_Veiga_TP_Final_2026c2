#ifndef CLIENT_CONEXION_H_
#define CLIENT_CONEXION_H_

#include <atomic>
#include <optional>

#include "../common/message.h"
#include "../common/queue.h"

#include "client_protocol.h"
#include "client_receiver.h"
#include "client_sender.h"

class Conexion {
    ClientProtocol protocol;
    Queue<ClientMessage> cola_send;
    Queue<ServerMessage> cola_recv;
    ClientSender sender;
    ClientReceiver receiver;
    std::atomic<bool> conectado{true};

    void desconectar();

public:
    Conexion(const char* host, const char* port);

    void send(const ClientMessage& msg);
    std::optional<ServerMessage> try_pop_event();
    bool is_connected() const;

    ~Conexion();
    Conexion(const Conexion&) = delete;
    Conexion& operator=(const Conexion&) = delete;
};

#endif
