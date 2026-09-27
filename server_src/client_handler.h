#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H
#include "../common_src/socket.h"

#include "game_manager.h"
#include "server_protocol.h"
#include "thread.h"


class ClientHandler: public Thread {
    ServerProtocol protocol;
    GameManager& manager;

public:
    ClientHandler(Socket peer, GameManager& manager);

    // Sobreescribe la clase run() de Thread que no está implementada
    void run() override;

    // Ademas de cambiar el bool keep_running del thread a false, cierra el socket del protocolo
    void stop() override;

    // Deshabilito copia
    ClientHandler(const ClientHandler&) = delete;
    ClientHandler& operator=(const ClientHandler&) = delete;
};


#endif
