#include "server_protocol.h"

#include "../common/byte_io.h"

ClientMessage ServerProtocol::receive_message_from_client() {
    const Operation operation = static_cast<Operation>(recv_u8(socket));
    switch (operation) {
        case Operation::JOIN: {
            return JoinCommand{};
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
                    //TODO: Manejo de errores movimiento invalido
                    throw std::invalid_argument("");
            }
        }
        default:
            //TODO: Manejo de errores operacion invalida
            throw std::invalid_argument("");
    }
}

void ServerProtocol::send_event_to_client(const ServerMessage &message) {
    //TODO: Usaron std::variant en protocol.h asi que no puedo usar case switch aca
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
