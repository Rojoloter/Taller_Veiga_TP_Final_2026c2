#include "server_protocol.h"

#include "../common/byte_io.h"

#include <stdexcept>

ClientMessage ServerProtocol::receive_message_body(Operation operation) {
    switch (operation) {
        case Operation::JOIN:
            return JoinCommand{};
        case Operation::MOVE: {
            const Direction direction = static_cast<Direction>(recv_u8(socket));
            switch (direction) {
                case Direction::UP:
                case Direction::DOWN:
                case Direction::LEFT:
                case Direction::RIGHT:
                    return MoveCommand{direction};
                default:
                    // TODO: manejo de errores, movimiento inválido
                    throw std::invalid_argument("Dirección inválida");
            }
        }
        default:
            // TODO: manejo de errores, operación inválida
            throw std::invalid_argument("Operación inválida");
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

void ServerProtocol::send_event_to_client(const ServerMessage &message) {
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
        // TODO: Manejo de errores evento invalido
    }
}
