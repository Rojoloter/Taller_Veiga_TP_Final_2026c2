#ifndef BYTE_IO_H
#define BYTE_IO_H

#include <cstdint>
#include <stdexcept>

#include "socket.h"

struct ConnectionClosed: public std::runtime_error {
    ConnectionClosed(): std::runtime_error("The connection was closed") {}
};


void send_u8(Socket& socket, uint8_t value);
uint8_t recv_u8(Socket& socket);

bool try_recv_u8(Socket& socket, uint8_t& value);

void send_u16(Socket& socket, uint16_t value);
uint16_t recv_u16(Socket& socket);

void send_i16(Socket& socket, int16_t value);
int16_t recv_i16(Socket& socket);

#endif
