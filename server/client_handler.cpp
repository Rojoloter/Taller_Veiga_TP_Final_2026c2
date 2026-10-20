#include "client_handler.h"

#include <utility>

ClientHandler::ClientHandler(Socket peer, GameManager& manager):
        protocol(std::move(peer)),
        event_queue(),
        receiver(protocol, manager, event_queue),
        sender(event_queue,
               [this](const ServerMessage& msg) { protocol.send_event_to_client(msg); }) {}

void ClientHandler::start() {
    receiver.start();
    sender.start();
}

void ClientHandler::stop() { protocol.stop(); }

void ClientHandler::join() {
    receiver.join();
    sender.join();
}

bool ClientHandler::is_dead() const { return !receiver.is_alive() && !sender.is_alive(); }
