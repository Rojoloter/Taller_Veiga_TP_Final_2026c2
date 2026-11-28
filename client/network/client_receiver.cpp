#include "client_receiver.h"

#include <stdexcept>

#include "../../common/network/byte_io.h"

ClientReceiver::ClientReceiver(Queue<ServerMessage>& queue, ClientProtocol& protocol):
        queue(queue), protocol(protocol) {}

void ClientReceiver::run() {
    try {
        while (should_keep_running()) {
            queue.push(protocol.receive_event_from_server());
        }
    } catch (const ClosedQueue&) {
        // Se cerró la cola de entrada: fin normal.
    } catch (const ConnectionClosed&) {
        // El servidor cerró la conexión: fin normal.
    } catch (...) {
        // Falla inesperada: cerramos la cola igual y dejamos que
        // Thread::main la informe.
        close_queue();
        throw;
    }
    close_queue();
}

void ClientReceiver::close_queue() {
    try {
        queue.close();
    } catch (const std::runtime_error&) {
        // Ya estaba cerrada.
    }
}
