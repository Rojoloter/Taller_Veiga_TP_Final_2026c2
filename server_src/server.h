#ifndef SERVER_H
#define SERVER_H

#include <list>

#include "../common_src/socket.h"

#include "client_handler.h"
#include "thread.h"

class Server : public Thread {
    Socket acc_socket;
    std::list<ClientHandler> clients;

    // Limpia los clientes muertos de la lista de clientes
    void reap_dead();

public:
    explicit Server(const char* port);

    // Loop principal que lee del cliente, aplica el comando recibido y envia la respuesta
    void run() override;

    // Ademas de cambiar el bool keep_running del thread a false, cierra el socket aceptador
    void stop() override;

    // Deshabilito copia
    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;
};


#endif
