#include "byte_io.h"

#include <cstring>

#include <arpa/inet.h>

void send_u8(Socket& socket, uint8_t value) {
    if (socket.sendall(&value, sizeof(value)) == 0) {
        throw ConnectionClosed();
    }
}

bool try_recv_u8(Socket& socket, uint8_t& value) {
    value = 0;
    return socket.recvall(&value, sizeof(value)) != 0;
}

uint8_t recv_u8(Socket& socket) {
    uint8_t value = 0;
    if (!try_recv_u8(socket, value)) {
        throw ConnectionClosed();
    }
    return value;
}

void send_u16(Socket& socket, uint16_t value) {
    uint16_t net_value = htons(value);
    if (socket.sendall(&net_value, sizeof(net_value)) == 0) {
        throw ConnectionClosed();
    }
}

uint16_t recv_u16(Socket& socket) {
    uint16_t net_value = 0;
    if (socket.recvall(&net_value, sizeof(net_value)) == 0) {
        throw ConnectionClosed();
    }
    return ntohs(net_value);
}

void send_i16(Socket& socket, int16_t value) {
    uint16_t raw;
    std::memcpy(&raw, &value, sizeof(raw));
    send_u16(socket, raw);
}

int16_t recv_i16(Socket& socket) {
    uint16_t raw = recv_u16(socket);
    int16_t value;
    std::memcpy(&value, &raw, sizeof(value));
    return value;
}
