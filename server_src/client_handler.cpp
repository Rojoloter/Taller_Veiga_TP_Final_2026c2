#include "client_handler.h"

#include <utility>

#include "server_error.h"

ClientHandler::ClientHandler(Socket peer, GameManager& manager):
        protocol(std::move(peer)), manager(manager) {}

void ClientHandler::run() {
    try {
        while (should_keep_running()) {
            Command cmd = protocol.receive_command_from_client();
            if (protocol.is_closed()) {
                break;
            }
            uint8_t response = 0;
            switch (cmd.operation) {
                case Operation::CREATE: {
                    try {
                        manager.create_game(cmd.game_name, cmd.max_players);
                        protocol.send_response_to_client(response);
                    } catch (const GameAlreadyExistsError&) {
                        response = 1;
                        protocol.send_response_to_client(response);
                    }
                    break;
                }
                case Operation::JOIN:
                    try {
                        manager.join_game(cmd.game_name);
                        protocol.send_response_to_client(response);
                    } catch (const GameNotFoundError&) {
                        response = 1;
                        protocol.send_response_to_client(response);
                    } catch (const GameFullError&) {
                        response = 1;
                        protocol.send_response_to_client(response);
                    }
                    break;
                case Operation::LIST:
                    protocol.send_list(manager.list_games());
                    break;
            }
        }
    } catch (const ClientDisconnectError&) {
        // Se desconectó el cliente
    }
}

void ClientHandler::stop() {
    Thread::stop();
    protocol.stop();
}
