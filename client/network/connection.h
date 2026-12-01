#ifndef CLIENT_CONNECTION_H
#define CLIENT_CONNECTION_H

#include <atomic>
#include <optional>

#include "../../common/messages/commands.h"
#include "../../common/messages/events.h"
#include "../../common/threads/queue.h"

#include "client_protocol.h"
#include "client_receiver.h"
#include "client_sender.h"

// Fase de partida del cliente: levanta ClientSender y ClientReceiver sobre
// un protocolo que ya pasó por el Lobby (ya está unido a una partida).
// No es dueña del protocolo, pero al destruirse corta la conexión
// (protocol.stop()) para frenar los hilos.
class Connection {
    ClientProtocol& protocol;
    Queue<ClientMessage> cola_send;
    Queue<ServerMessage> cola_recv;
    ClientSender sender;
    ClientReceiver receiver;
    // Único criterio de "desconectado": se pone en false cuando cualquiera de
    // las dos colas avisa que su hilo terminó (ClosedQueue).
    std::atomic<bool> conectado{true};

    void disconnect();

public:
    explicit Connection(ClientProtocol& protocol);

    // Encola un comando para el server. Si la conexión ya se cayó, el comando
    // se descarta y la conexión queda marcada como perdida.
    void send(const ClientMessage& msg);

    // Próximo evento del server, si hay alguno. Nunca bloquea.
    std::optional<ServerMessage> try_pop_event();

    bool is_connected() const;

    ~Connection();
    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;
};

#endif
