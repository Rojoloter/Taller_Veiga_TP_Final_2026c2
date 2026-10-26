#include "server_protocol.h"

#include <string>
#include <utility>
#include <variant>

#include "../common/byte_io.h"
#include "server_error.h"

ClientMessage ServerProtocol::receive_message_body(Operation operation) {
    switch (operation) {
        case Operation::JOIN: {
            // TODO: el parseo no deberia estar en recieve_message_body
            std::string inv_code = recv_string(socket);
            std::string player_name = recv_string(socket);
            if (inv_code.empty()) {
                throw InvalidNameLenError();
            }
            return JoinCommand{std::move(inv_code), std::move(player_name)};
        }
        case Operation::MOVE: {
            const Direction direction = static_cast<Direction>(recv_u8(socket));
            switch (direction) {
                case Direction::UP:
                case Direction::DOWN:
                case Direction::LEFT:
                case Direction::RIGHT:
                    return MoveCommand{direction};
                default:
                    throw InvalidMovementError();
            }
        }
        default:
            throw InvalidOperationError();
    }
}

ClientMessage ServerProtocol::receive_message_from_client() {
    const Operation operation = static_cast<Operation>(recv_u8(socket));
    return receive_message_body(operation);
}

bool ServerProtocol::try_receive_message(ClientMessage& message) {
    uint8_t operation_byte;
    if (!try_recv_u8(socket, operation_byte)) {
        return false;  // el cliente cerró limpio, entre mensajes
    }
    message = receive_message_body(static_cast<Operation>(operation_byte));
    return true;
}

void ServerProtocol::send_event_to_client(const ServerMessage& message) {
    if (std::holds_alternative<PlayerJoinedEvent>(message)) {
        const PlayerJoinedEvent& event = std::get<PlayerJoinedEvent>(message);
        send_u8(socket, static_cast<uint8_t>(Event::PLAYER_JOINED));
        send_u8(socket, event.id);
        send_i16(socket, event.pos.x);
        send_i16(socket, event.pos.y);
    } else if (std::holds_alternative<PlayerMovedEvent>(message)) {
        const PlayerMovedEvent& event = std::get<PlayerMovedEvent>(message);
        send_u8(socket, static_cast<uint8_t>(Event::PLAYER_MOVED));
        send_u8(socket, event.id);
        send_i16(socket, event.pos.x);
        send_i16(socket, event.pos.y);
    } else if (std::holds_alternative<PlayerLeftEvent>(message)) {
        const PlayerLeftEvent& event = std::get<PlayerLeftEvent>(message);
        send_u8(socket, static_cast<uint8_t>(Event::PLAYER_LEFT));
        send_u8(socket, event.id);
    } else if (std::holds_alternative<YourIdEvent>(message)) {
        const YourIdEvent& event = std::get<YourIdEvent>(message);
        send_u8(socket, static_cast<uint8_t>(Event::YOUR_ID));
        send_u8(socket, event.id);
    } else {
        throw InvalidEventError();
    }
}

bool ServerProtocol::try_receive_lobby_command(LobbyCommand& command) {
    uint8_t operation_byte = 0;
    if (!try_recv_u8(socket, operation_byte)) {
        return false;  // el cliente se fue antes de mandar un comando
    }
    switch (static_cast<Operation>(operation_byte)) {
        case Operation::JOIN: {
            std::string inv_code = recv_string(socket);
            std::string player_name = recv_string(socket);
            command = JoinCommand{std::move(inv_code), std::move(player_name)};
            return true;
        }
        case Operation::CREATE: {
            std::string game_name = recv_string(socket);
            std::string player_name = recv_string(socket);
            command = CreateCommand{std::move(game_name), std::move(player_name)};
            return true;
        }
        default:
            throw InvalidOperationError();
    }
}

void ServerProtocol::send_lobby_response(const LobbyResponse& response) {
    if (std::holds_alternative<JoinedEvent>(response)) {
        const JoinedEvent& joined = std::get<JoinedEvent>(response);
        send_u8(socket, static_cast<uint8_t>(Event::JOINED));
        send_u8(socket, joined.id);
        send_string(socket, joined.inv_code);
    } else if (std::holds_alternative<LobbyErrorEvent>(response)) {
        const LobbyErrorEvent& error = std::get<LobbyErrorEvent>(response);
        send_u8(socket, static_cast<uint8_t>(Event::LOBBY_ERROR));
        send_string(socket, error.reason);
    } else {
        throw InvalidEventError();
    }
}
