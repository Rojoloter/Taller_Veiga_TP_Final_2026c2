#include "server/network/server_receiver.h"

#include <iostream>
#include <stdexcept>
#include <variant>

#include "common/messages/commands.h"
#include "common/network/byte_io.h"

#include "server/server_error.h"

ServerReceiver::ServerReceiver(ServerProtocol& protocol, GameManager& manager,
                               Queue<ServerMessage>& event_queue, ServerSender& sender):
        protocol(protocol), manager(manager), event_queue(event_queue), sender(sender) {}

void ServerReceiver::run() {
    try {
        std::optional<JoinResult> joined = lobby();  // estado LOBBY
        if (joined) {
            sender.start();             // cambio de estado
            receive_commands(*joined);  // estado EN PARTIDA
            joined->match.remove_player(joined->id);
        }
    } catch (const std::exception& e) {
        // Se cortó la conexión o llegó algo inválido durante el lobby.
        std::cerr << "Error con un cliente en el lobby: " << e.what() << std::endl;
    }
    close_event_queue();
}

std::optional<JoinResult> ServerReceiver::lobby() {
    LobbyCommand command;
    while (should_keep_running() && protocol.try_receive_lobby_command(command)) {
        // Pedir los mapas no une a ninguna partida: se responde y se sigue en el lobby.
        if (std::holds_alternative<ListMapsCommand>(command)) {
            protocol.send_lobby_response(MapsEvent{manager.list_maps()});
            continue;
        }
        std::optional<JoinResult> joined;
        try {
            if (const auto* list = std::get_if<ListSavedGamesCommand>(&command)) {
                protocol.send_lobby_response(
                        SavedGamesEvent{manager.list_saved_games(list->games)});
                continue;
            }
            joined.emplace(execute(command));
        } catch (const ServerError& e) {
            protocol.send_lobby_response(LobbyErrorEvent{e.what()});
            continue;  // el cliente puede reintentar
        }

        try {
            protocol.send_lobby_response(JoinedEvent{joined->id, joined->match.get_code()});
        } catch (...) {
            // Ya estaba unido a la partida: hay que darse de baja antes de que
            // se destruya event_queue, o la Match se queda con un puntero colgante.
            joined->match.remove_player(joined->id);
            throw;
        }
        return joined;
    }
    return std::nullopt;
}

void ServerReceiver::receive_commands(const JoinResult& join_result) {
    try {
        ClientMessage msg;
        while (should_keep_running() && protocol.try_receive_message(msg)) {
            // El JOIN es del lobby y el Disconnect lo genera el server: ninguno
            // de los dos puede llegar del cliente durante la partida.
            if (std::holds_alternative<JoinCommand>(msg) ||
                std::holds_alternative<DisconnectCommand>(msg)) {
                throw InvalidOperationError();
            }
            join_result.command_queue.push(PlayerCommand{join_result.id, msg});
        }
    } catch (const ConnectionClosed&) {
        // Se cortó a mitad de un mensaje: fin normal.
    } catch (const ClosedQueue&) {
        // La partida cerró su cola.
    } catch (const std::exception& e) {
        // Mensaje inválido u otro error: se corta la conexión de este cliente.
        std::cerr << "Error con un cliente: " << e.what() << std::endl;
    }
}

void ServerReceiver::close_event_queue() {
    try {
        event_queue.close();
    } catch (const std::runtime_error&) {
        // Ya estaba cerrada (por ejemplo, la cerró el Sender).
    }
}

JoinResult ServerReceiver::execute(const LobbyCommand& command) {
    if (const CreateCommand* create = std::get_if<CreateCommand>(&command)) {
        return manager.create_game(create->game_name, create->player_name, create->hairstyle,
                                   create->map_name, event_queue);
    }
    const JoinCommand& join = std::get<JoinCommand>(command);
    return manager.join_game(join.inv_code, join.player_name, join.hairstyle, event_queue);
}
