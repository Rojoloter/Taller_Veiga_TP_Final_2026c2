#include "server_protocol.h"
#include <vector>

#include "server_error.h"
#include "../common/byte_io.h"

ClientMessage ServerProtocol::receive_message_body(Operation operation) {
    switch (operation) {
        case Operation::JOIN: {
            const uint16_t code_size = recv_u16(socket);
            if (code_size == 0) {
                throw InvalidNameLenError();
            }
            std::vector<char> buffer(code_size);
            const int received = socket.recvall(buffer.data(), code_size); //TODO: Agregar metodo en byte_io.cpp
            if (received == 0) {
                throw ConnectionClosed();
            }
            std::string inv_code = std::string(buffer.begin(), buffer.end());
            return JoinCommand{inv_code};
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
