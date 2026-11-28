#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include "common/messages/events.h"
#include "common/network/protocol.h"
#include "common/network/socket.h"
#include "common/threads/queue.h"

#include "server/match/game_manager.h"
#include "server/network/server_protocol.h"
#include "server/network/server_receiver.h"
#include "server/network/server_sender.h"

// Representa a un cliente conectado. No es un hilo: agrupa los dos hilos
// que atienden su conexión (uno recibe, otro envía).
class ClientHandler {
    // El orden importa: protocol y event_queue se construyen antes y se
    // destruyen después que los hilos que los usan.
    ServerProtocol protocol;
    Queue<ServerMessage> event_queue;
    ServerSender sender;
    ServerReceiver receiver;

public:
    ClientHandler(Socket peer, GameManager& manager);

    // Arranca el hilo receiver; el receiver arranca el sender después del lobby.
    void start();

    // Corta la conexión. Los hilos terminan por su cuenta y el jugador
    // se da de baja de la partida.
    void stop();

    // Espera a que terminen los dos hilos.
    void join();

    // True si los dos hilos ya terminaron (el cliente se fue).
    bool is_dead() const;

    ClientHandler(const ClientHandler&) = delete;
    ClientHandler& operator=(const ClientHandler&) = delete;
};

#endif
