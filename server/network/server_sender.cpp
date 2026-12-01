#include "server/network/server_sender.h"

#include <stdexcept>

#include "common/network/byte_io.h"

ServerSender::ServerSender(Queue<ServerMessage>& queue, ServerProtocol& protocol):
        queue(queue), protocol(protocol) {}

void ServerSender::run() {
    try {
        while (should_keep_running()) {
            protocol.send_event_to_client(queue.pop());
        }
    } catch (const ClosedQueue&) {
        // Se cerró la cola: fin normal.
    } catch (const ConnectionClosed&) {
        // El cliente se desconectó: fin normal.
    } catch (...) {
        // Falla inesperada: cerramos la cola igual y dejamos que
        // Thread::main la informe.
        close_queue();
        throw;
    }
    close_queue();
}

void ServerSender::stop() {
    Thread::stop();
    close_queue();
}

void ServerSender::close_queue() {
    try {
        queue.close();
    } catch (const std::runtime_error&) {
        // Ya estaba cerrada.
    }
}
