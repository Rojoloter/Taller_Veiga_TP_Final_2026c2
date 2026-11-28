#ifndef BYTE_IO_H
#define BYTE_IO_H

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "socket.h"

// El otro extremo cerró (o se cayó) la conexión.
struct ConnectionClosed: public std::runtime_error {
    ConnectionClosed(): std::runtime_error("The connection was closed") {}
};

/*
 * Envío: el mensaje se arma entero en memoria con un Encoder y después se
 * manda con un solo send_message() (un sendall). Así no hay una syscall por
 * campo, cada mensaje viaja como una unidad y se evitan las ráfagas de
 * escrituras chicas que interactúan mal con TCP.
 *
 * Formato: enteros en orden de red (big-endian); un string viaja como
 * [largo u16][bytes].
 * */
class Encoder {
    std::vector<uint8_t> buffer;

public:
    Encoder& put_u8(uint8_t value);
    Encoder& put_u16(uint16_t value);
    Encoder& put_i16(int16_t value);
    Encoder& put_u32(uint32_t value);
    // Lanza std::length_error si el string no entra en un largo u16 (más de
    // 65535 bytes).
    Encoder& put_string(const std::string& value);

    const std::vector<uint8_t>& bytes() const { return buffer; }
};

// Manda el mensaje entero con un solo sendall. Lanza ConnectionClosed si la
// conexión está cerrada o se cae.
void send_message(Socket& socket, const Encoder& message);

/*
 * Recepción: campo por campo. Todos los recv_* lanzan ConnectionClosed si la
 * conexión se cierra o se cae a mitad de un campo.
 * */

uint8_t recv_u8(Socket& socket);

// Como recv_u8, pero devuelve false (en lugar de lanzar) si el otro extremo
// cerró la conexión de forma limpia antes del primer byte. Sirve para leer el
// opcode del próximo mensaje.
bool try_recv_u8(Socket& socket, uint8_t& value);

uint16_t recv_u16(Socket& socket);
int16_t recv_i16(Socket& socket);
uint32_t recv_u32(Socket& socket);
std::string recv_string(Socket& socket);

#endif
