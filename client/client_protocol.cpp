#include "client_protocol.h"

#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

#include "../common/byte_io.h"
#include "../common/zone_io.h"

namespace {

// Serialización de cada comando: [opcode][campos...].

Encoder encode(const JoinCommand& command) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::JOIN))
            .put_string(command.inv_code)
            .put_string(command.player_name)
            .put_u8(command.hairstyle);
    return message;
}

Encoder encode(const CreateCommand& command) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::CREATE))
            .put_string(command.game_name)
            .put_string(command.player_name)
            .put_u8(command.hairstyle);
    return message;
}

Encoder encode(const MoveCommand& command) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::MOVE)).put_u8(static_cast<uint8_t>(command.dir));
    return message;
}

// El DisconnectCommand lo genera el server cuando un cliente se va: nunca
// viaja por el socket.
Encoder encode(const DisconnectCommand&) { throw std::logic_error("MENSAJE DESCONOCIDO"); }

}  // namespace

void ClientProtocol::send_lobby_command(const LobbyCommand& command) {
    std::visit([this](const auto& cmd) { send_message(socket, encode(cmd)); }, command);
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
    std::visit([this](const auto& cmd) { send_message(socket, encode(cmd)); }, message);
}

ServerMessage ClientProtocol::receive_event_from_server() {
    const Event evento = static_cast<Event>(recv_u8(socket));
    switch (evento) {
        case Event::PLAYER_JOINED: {
            const PlayerId id = recv_u8(socket);
            const int16_t x = recv_i16(socket);
            const int16_t y = recv_i16(socket);
            const HairstyleId hairstyle = recv_u8(socket);
            return PlayerJoinedEvent{id, {x, y},hairstyle};
        }
        case Event::PLAYER_MOVED: {
            const PlayerId id = recv_u8(socket);
            const int16_t x = recv_i16(socket);
            const int16_t y = recv_i16(socket);
            return PlayerMovedEvent{id, {x, y}};
        }
        case Event::PLAYER_LEFT:
            return PlayerLeftEvent{recv_u8(socket)};
        case Event::ZONE:
            return ZoneEvent{recv_zone(socket)};
        default:
            throw std::invalid_argument("EVENTO DESCONOCIDO");
    }
}
