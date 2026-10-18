#ifndef SERVER_PROTOCOL_H
#define SERVER_PROTOCOL_H
#include "../common/protocol.h"


class ServerProtocol: public Protocol{


public:
    // Hereda los constructores de la clase padre
    using Protocol::Protocol;

    // Recibe un mensaje del cliente
    ClientMessage receive_message_from_client();

    // Manda un evento al cliente
    void send_event_to_client(const ServerMessage& message);
};


#endif
