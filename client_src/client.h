#ifndef CLIENT_H
#define CLIENT_H

#include <string>

#include "../common_src/socket.h"


class Client {
    Socket socket;

public:
    Client(const char* hostname, const char* port);

    // Loop principal, se comunica con el server a traves del protocolo
    void run();

    // Deshabilito copia
    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;
};


#endif
