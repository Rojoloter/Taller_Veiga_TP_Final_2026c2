#ifndef ZONE_IO_H
#define ZONE_IO_H

#include "../network/byte_io.h"

#include "map.h"

// Serialización de una zona del mapa para mandarla por el socket.

// Agrega la zona al mensaje. No lo envía: eso lo hace send_message.
void put_zone(Encoder& message, const Zone& zone);

// Lee una zona del socket
Zone recv_zone(Socket& socket);

// Qué zona es (tipo y nivel de la caverna): [tipo u8][nivel u8].
void put_zone_id(Encoder& message, ZoneId id);
ZoneId recv_zone_id(Socket& socket);

#endif
