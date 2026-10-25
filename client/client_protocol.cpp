#include "client_protocol.h"


void ClientProtocol::send_command_to_server(const ClientMessage& message) {
    if (std::holds_alternative<JoinCommand>(message)) {
        const JoinCommand& command = std::get<JoinCommand>(message);
        send_u8(socket, static_cast<uint8_t>(Operation::JOIN));
        send_u16(socket, static_cast<uint16_t>(command.inv_code.size()));
        socket.sendall(command.inv_code.data(), command.inv_code.size());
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
