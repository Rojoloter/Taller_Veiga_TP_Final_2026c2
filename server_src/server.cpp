#include "server.h"

#include <utility>

#include "../common_src/liberror.h"

#include "game_manager.h"

Server::Server(const char* port): acc_socket(port) {}

void Server::reap_dead() {
    clients.remove_if([](ClientHandler& c) {
        if (!c.is_alive()) {
            c.join();
            return true;
        }
        return false;
    });
}

void Server::run() {
    ServerPrinter printer = ServerPrinter();
    printer.start();
    GameManager manager = GameManager(printer);
    try {
        while (should_keep_running()) {
            Socket peer = acc_socket.accept();
            clients.emplace_back(std::move(peer), manager);
            clients.back().start();
            reap_dead();
        }
    } catch (const LibError&) {
        // Se cerró el socket aceptador
    }
    for (ClientHandler& client: clients) {
        client.stop();
        client.join();
    }
    printer.stop();
    printer.join();
}

void Server::stop() {
    Thread::stop();
    acc_socket.shutdown(2);  // SHUT_RDWR
    acc_socket.close();
}
