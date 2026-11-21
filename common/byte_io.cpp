#include "byte_io.h"

#include <cstring>
#include <limits>

#include <arpa/inet.h>

#include "liberror.h"

namespace {

// Recibe exactamente `n` bytes. Devuelve `false` si la conexión se cerró de
// forma limpia antes del primer byte; si se corta a mitad de campo (o se
// cae), lanza ConnectionClosed.
bool recv_exact(Socket& s, void* data, unsigned int n) {
    try {
        return s.recvall(data, n) != 0;
    } catch (const LibError&) {
        throw ConnectionClosed();
    }
}

}  // namespace

Encoder& Encoder::put_u8(uint8_t value) {
    buffer.push_back(value);
    return *this;
}

Encoder& Encoder::put_u16(uint16_t value) {
    const uint16_t net_value = htons(value);
    const auto* bytes = reinterpret_cast<const uint8_t*>(&net_value);
    buffer.insert(buffer.end(), bytes, bytes + sizeof(net_value));
    return *this;
}

Encoder& Encoder::put_i16(int16_t value) {
    uint16_t raw;
    std::memcpy(&raw, &value, sizeof(raw));
    return put_u16(raw);
}

Encoder& Encoder::put_u32(uint32_t value) {
    const uint32_t net_value = htonl(value);
    const auto* bytes = reinterpret_cast<const uint8_t*>(&net_value);
    buffer.insert(buffer.end(), bytes, bytes + sizeof(net_value));
    return *this;
}

Encoder& Encoder::put_string(const std::string& value) {
    if (value.size() > std::numeric_limits<uint16_t>::max()) {
        throw std::length_error("string too long to send");
    }
    put_u16(static_cast<uint16_t>(value.size()));
    buffer.insert(buffer.end(), value.begin(), value.end());
    return *this;
}

void send_message(Socket& socket, const Encoder& message) {
    const std::vector<uint8_t>& bytes = message.bytes();
    try {
        // Todo mensaje tiene al menos su opcode, así que un 0 acá siempre
        // significa que la conexión está cerrada.
        if (socket.sendall(bytes.data(), bytes.size()) == 0) {
            throw ConnectionClosed();
        }
    } catch (const LibError&) {
        throw ConnectionClosed();
    }
}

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

uint16_t recv_u16(Socket& socket) {
    uint16_t net_value = 0;
    if (!recv_exact(socket, &net_value, sizeof(net_value))) {
        throw ConnectionClosed();
    }
    return ntohs(net_value);
}

int16_t recv_i16(Socket& socket) {
    const uint16_t raw = recv_u16(socket);
    int16_t value;
    std::memcpy(&value, &raw, sizeof(value));
    return value;
}

uint32_t recv_u32(Socket& socket) {
    uint32_t net_value = 0;
    if (!recv_exact(socket, &net_value, sizeof(net_value))) {
        throw ConnectionClosed();
    }
    return ntohl(net_value);
}

std::string recv_string(Socket& socket) {
    const uint16_t size = recv_u16(socket);
    std::string value(size, '\0');
    if (size > 0 && !recv_exact(socket, value.data(), size)) {
        throw ConnectionClosed();
    }
    return value;
}
