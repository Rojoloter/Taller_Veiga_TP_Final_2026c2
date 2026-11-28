#ifndef SERVER_PROTOCOL_H
#define SERVER_PROTOCOL_H

#include "../common/messages/commands.h"
#include "../common/messages/events.h"
#include "../common/messages/opcodes.h"
#include "../common/network/protocol.h"

class ServerProtocol: public Protocol {
    // Lee del socket el resto del mensaje según la operación ya recibida.
    ClientMessage receive_message_body(Operation operation);

public:
    using Protocol::Protocol;

    // --- Lobby (sincrónico, antes de levantar el ServerSender) ---

    // Recibe CREATE, JOIN, LIST_MAPS o LIST_SAVED_GAMES. Devuelve false si el
    // cliente se fue antes de mandar un comando.
    bool try_receive_lobby_command(LobbyCommand& command);

    // Responde a una consulta o al intento de entrar a una partida.
    void send_lobby_response(const LobbyResponse& response);

    // --- Partida (desde los hilos ServerReceiver y ServerSender) ---

    // Recibe un mensaje del cliente
    ClientMessage receive_message_from_client();

    // Intenta recibir un mensaje del cliente. Devuelve false si el cliente
    // cerró limpio, entre mensajes.
    bool try_receive_message(ClientMessage& message);

    // Manda un evento al cliente
    void send_event_to_client(const ServerMessage& message);
};

#endif
