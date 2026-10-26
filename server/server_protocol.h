#ifndef SERVER_PROTOCOL_H
#define SERVER_PROTOCOL_H
#include "../common/protocol.h"


class ServerProtocol: public Protocol {

    // Lee del socket el resto del mensaje según la operación ya recibida.
    ClientMessage receive_message_body(Operation operation);


public:
    // Hereda los constructores de la clase padre
    using Protocol::Protocol;

    // Recibe un mensaje del cliente
    ClientMessage receive_message_from_client();

    // Intenta recibir un mensaje del cliente
    bool try_receive_message(ClientMessage& message);

    // Manda un evento al cliente
    void send_event_to_client(const ServerMessage& message);

    // Lobby (sincrónico, antes de levantar el ServerSender)
    bool try_receive_lobby_command(LobbyCommand& command);

    // Responde a un CREATE o JOIN: JOINED si entró, LOBBY_ERROR si no.
    void send_lobby_response(const LobbyResponse& response);
};


#endif
