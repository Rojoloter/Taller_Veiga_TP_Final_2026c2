#include "server_receiver.h"

#include <iostream>
#include <stdexcept>
#include <variant>

#include "../common/byte_io.h"

#include "server_error.h"

ServerReceiver::ServerReceiver(ServerProtocol& protocol, GameManager& manager,
                               Queue<ServerMessage>& event_queue):
        protocol(protocol), manager(manager), event_queue(event_queue) {}

void ServerReceiver::run() {
    try {
        // TODO: primero manejar el state de lobby y una vez que lo termina de manejar, levantar el
        // hilo sender espera que el primer comando mandado por el cliente sea JOIN
        if (wait_for_join()) {
            JoinResult join_result = manager.join_game(DEFAULT_MATCH_NAME, event_queue);

            receive_commands(join_result);

            // La Match deja de usar event_queue a partir de acá.
            join_result.match.remove_player(join_result.id);
        }
    } catch (const ServerError& e) {
        // No se pudo unir (partida llena o inexistente).
        // TODO: avisarle al cliente cuando el protocolo tenga un evento de error.
        std::cerr << e.what() << std::endl;
    } catch (const std::exception& e) {
        // Error en la fase lobby: se cortó la conexión o mandó algo inválido.
        std::cerr << "Error con un cliente: " << e.what() << std::endl;
    }
    close_event_queue();
}

bool ServerReceiver::wait_for_join() {
    ClientMessage msg;
    if (!protocol.try_receive_message(msg)) {
        return false;  // se fue antes de unirse
    }
    // TODO: el JOIN va a traer el código de la partida.
    return std::holds_alternative<JoinCommand>(msg);
}

void ServerReceiver::receive_commands(const JoinResult& join_result) {
    try {
        ClientMessage msg;
        while (should_keep_running() && protocol.try_receive_message(msg)) {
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
