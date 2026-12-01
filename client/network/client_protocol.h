#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include "../../common/messages/commands.h"
#include "../../common/messages/events.h"
#include "../../common/network/protocol.h"

class ClientProtocol: public Protocol {
public:
    using Protocol::Protocol;

    // --- Lobby (sincrónico, antes de levantar Sender y Receiver) ---

    // Manda un CREATE o un JOIN.
    void send_lobby_command(const LobbyCommand& command);

    // Espera la respuesta del server a un CREATE o JOIN: JoinedEvent si
    // entró, LobbyErrorEvent si no.
    LobbyResponse receive_lobby_response();

    // --- Partida (desde los hilos ClientSender y ClientReceiver) ---

    void send_command_to_server(const ClientMessage& message);
    ServerMessage receive_event_from_server();
};

#endif
