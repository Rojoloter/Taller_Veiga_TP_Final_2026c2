#include "protocol.h"

#include <exception>
#include <utility>

#include <sys/socket.h>

Protocol::Protocol(Socket skt): socket(std::move(skt)) {}

bool Protocol::is_closed() const {
    return socket.is_stream_recv_closed() || socket.is_stream_send_closed();
}

void Protocol::stop() {
    // Solo shutdown: despierta al hilo que esté bloqueado en recv/send sin
    // liberar el fd mientras lo sigue usando. El close lo hace ~Socket,
    // una vez que esos hilos ya hicieron join.
    try {
        socket.shutdown(SHUT_RDWR);
    } catch (const std::exception&) {
        // El otro extremo ya se había ido (ENOTCONN) o ya se llamó a
        // stop() antes: la conexión ya está cortada, no hay nada que hacer.
    }
}
