#include "client_protocol.h"

#include <string>
#include <utility>
#include <variant>

void ClientProtocol::send(const JoinCommand& command) {
    send_u8(socket, static_cast<uint8_t>(Operation::JOIN));
    send_string(socket, command.inv_code);
    send_string(socket, command.player_name);
}

void ClientProtocol::send(const CreateCommand& command) {
    send_u8(socket, static_cast<uint8_t>(Operation::CREATE));
    send_string(socket, command.game_name);
    send_string(socket, command.player_name);
}

void ClientProtocol::send_lobby_command(const LobbyCommand& command) {
    std::visit([this](const auto& cmd) { send(cmd); }, command);
}

LobbyResponse ClientProtocol::receive_lobby_response() {
    const Event evento = static_cast<Event>(recv_u8(socket));
    switch (evento) {
        case Event::JOINED: {
            const PlayerId id = recv_u8(socket);
            std::string inv_code = recv_string(socket);
            return JoinedEvent{id, std::move(inv_code)};
        }
        case Event::LOBBY_ERROR:
            return LobbyErrorEvent{recv_string(socket)};
        default:
            throw std::invalid_argument("EVENTO DE LOBBY DESCONOCIDO");
    }
}

void ClientProtocol::send_command_to_server(const ClientMessage& message) {
    if (std::holds_alternative<JoinCommand>(message)) {
        send(std::get<JoinCommand>(message));
    } else if (std::holds_alternative<MoveCommand>(message)) {
        const MoveCommand& cmd = std::get<MoveCommand>(message);
        send_u8(socket, static_cast<uint8_t>(Operation::MOVE));
        send_u8(socket, static_cast<uint8_t>(cmd.dir));
    } else {
        throw std::logic_error("MENSAJE DESCONOCIDO");
    }
}

ServerMessage ClientProtocol::recive_event_from_server() {
    const Event evento = static_cast<Event>(recv_u8(socket));
    switch (evento) {
        case Event::PLAYER_JOINED: {
            uint8_t id = recv_u8(socket);
            int16_t x = recv_i16(socket);
            int16_t y = recv_i16(socket);
            return PlayerJoinedEvent{id, {x, y}};
        }
        case Event::PLAYER_MOVED: {
            uint8_t id = recv_u8(socket);
            int16_t x = recv_i16(socket);
            int16_t y = recv_i16(socket);
            return PlayerMovedEvent{id, {x, y}};
        }
        case Event::PLAYER_LEFT:
            return PlayerLeftEvent{recv_u8(socket)};

        case Event::YOUR_ID:
            return YourIdEvent{recv_u8(socket)};
        default:
            throw std::invalid_argument("EVENTO DESCONOCIDO");
    }
}
