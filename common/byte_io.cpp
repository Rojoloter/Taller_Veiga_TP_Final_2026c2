#include "byte_io.h"

#include <cstring>

#include <arpa/inet.h>

#include "liberror.h"

// Envía exactamente `n` bytes. Cualquier corte de la conexión (el otro
// extremo cerró o se cayó) se informa como ConnectionClosed.
static void send_exact(Socket& s, const void* data, unsigned int n) {
    try {
        if (s.sendall(data, n) == 0) {
            throw ConnectionClosed();
        }
    } catch (const LibError&) {
        throw ConnectionClosed();
    }
}

// Recibe exactamente `n` bytes. Devuelve `false` si la conexión se cerró de
// forma limpia antes del primer byte; si se corta a mitad de campo (o se
// cae), lanza ConnectionClosed.
static bool recv_exact(Socket& s, void* data, unsigned int n) {
    try {
        return s.recvall(data, n) != 0;
    } catch (const LibError&) {
        throw ConnectionClosed();
    }
}

void send_u8(Socket& socket, uint8_t value) { send_exact(socket, &value, sizeof(value)); }

bool try_recv_u8(Socket& socket, uint8_t& value) {
    value = 0;
    return recv_exact(socket, &value, sizeof(value));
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
    send_exact(socket, &net_value, sizeof(net_value));
}

uint16_t recv_u16(Socket& socket) {
    uint16_t net_value = 0;
    if (!recv_exact(socket, &net_value, sizeof(net_value))) {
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
