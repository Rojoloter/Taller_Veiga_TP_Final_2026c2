#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include "../common/io_thread.h"
#include "../common/protocol.h"
#include "../common/queue.h"
#include "../common/socket.h"

#include "game_manager.h"
#include "server_protocol.h"
#include "server_receiver.h"

// Representa a un cliente conectado. No es un hilo: agrupa los dos hilos
// que atienden su conexión (uno recibe, otro envía).
class ClientHandler {
    // El orden importa: protocol y event_queue se construyen antes y se
    // destruyen después que los hilos que los usan.
    ServerProtocol protocol;
    Queue<ServerMessage> event_queue;
    ServerReceiver receiver;
    Sender<ServerMessage> sender;

public:
    ClientHandler(Socket peer, GameManager& manager);

    // Arranca los hilos de recepción y envío.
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
