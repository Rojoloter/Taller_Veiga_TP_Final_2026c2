#ifndef ACCEPTOR_H
#define ACCEPTOR_H

#include <list>

#include "common/network/socket.h"
#include "common/threads/thread.h"

#include "server/network/client_handler.h"
#include "server/match/game_manager.h"

class Acceptor: public Thread {
    Socket acc_socket;
    GameManager& manager;
    std::list<ClientHandler> clients;

    // Limpia los clientes muertos de la lista de clientes
    void reap_dead();

public:
    Acceptor(const char* port, GameManager& manager);

    // Acepta conexiones hasta que se cierre el socket aceptador y crea un
    // ClientHandler por cada una. Al terminar, frena y joinea a todos.
    void run() override;

    // Frena el loop y hace shutdown del socket aceptador para desbloquear accept().
    void stop() override;

    // Deshabilito copia
    Acceptor(const Acceptor&) = delete;
    Acceptor& operator=(const Acceptor&) = delete;
};

#endif
