#include "server/network/client_handler.h"

#include <utility>

ClientHandler::ClientHandler(Socket peer, GameManager& manager):
        protocol(std::move(peer)),
        event_queue(),
        sender(event_queue, protocol),
        receiver(protocol, manager, event_queue, sender) {}

void ClientHandler::start() { receiver.start(); }

void ClientHandler::stop() { protocol.stop(); }

void ClientHandler::join() {
    receiver.join();
    sender.join();
}

bool ClientHandler::is_dead() const { return !receiver.is_alive() && !sender.is_alive(); }
