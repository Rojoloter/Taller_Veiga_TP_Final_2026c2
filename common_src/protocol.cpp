#include "protocol.h"

#include <utility>

Protocol::Protocol(Socket skt): socket(std::move(skt)) {}

bool Protocol::is_closed() const {
    return socket.is_stream_recv_closed() || socket.is_stream_send_closed();
}
