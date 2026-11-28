#include "server/network/acceptor.h"

#include <utility>

#include <sys/socket.h>

#include "common/network/liberror.h"

Acceptor::Acceptor(const char* port, GameManager& manager): acc_socket(port), manager(manager) {}

void Acceptor::reap_dead() {
    clients.remove_if([](ClientHandler& c) {
        if (c.is_dead()) {
            c.join();
            return true;
        }
        return false;
    });
}

void Acceptor::run() {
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
    }
    for (ClientHandler& client: clients) {
        client.join();
    }
}

void Acceptor::stop() {
    Thread::stop();
    acc_socket.shutdown(SHUT_RDWR);
}
