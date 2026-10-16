#include "protocol.h"

#include <utility>

#include <sys/socket.h>

Protocol::Protocol(Socket skt): socket(std::move(skt)) {}

bool Protocol::is_closed() const {
    return socket.is_stream_recv_closed() || socket.is_stream_send_closed();
}

void Protocol::stop() {
    socket.shutdown(SHUT_RDWR);
    socket.close();
}
