#include "client_sender.h"

#include <stdexcept>

#include "../../common/network/byte_io.h"

ClientSender::ClientSender(Queue<ClientMessage>& queue, ClientProtocol& protocol):
        queue(queue), protocol(protocol) {}

void ClientSender::run() {
    try {
        while (should_keep_running()) {
            protocol.send_command_to_server(queue.pop());
        }
    } catch (const ClosedQueue&) {
        // Se cerró la cola: fin normal.
    } catch (const ConnectionClosed&) {
        // El servidor se fue: fin normal.
    } catch (...) {
        // Falla inesperada: cerramos la cola igual y dejamos que
        // Thread::main la informe.
        close_queue();
        throw;
    }
    close_queue();
}

void ClientSender::stop() {
    Thread::stop();
    close_queue();
}

void ClientSender::close_queue() {
    try {
        queue.close();
    } catch (const std::runtime_error&) {
        // Ya estaba cerrada.
    }
}
