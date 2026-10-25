#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include <stdexcept>

#include "../common/byte_io.h"
#include "../common/protocol.h"
class ClientProtocol: public Protocol {
    using Protocol::Protocol;

    void send(const JoinCommand& command);    // [JOIN][inv_code][player_name]
    void send(const CreateCommand& command);  // [CREATE][game_name][player_name]

public:
    // --- Lobby (sincrónico, antes de levantar Sender y Receiver) ---

    // Manda un CREATE o un JOIN.
    void send_lobby_command(const LobbyCommand& command);

    // Espera la respuesta del server a un CREATE o JOIN: JoinedEvent si
    // entró, LobbyErrorEvent si no.
    LobbyResponse receive_lobby_response();

    // --- Partida (desde los hilos ClientSender y ClientReceiver) ---

    ServerMessage recive_event_from_server();
    void send_command_to_server(const ClientMessage& message);
};

#endif
