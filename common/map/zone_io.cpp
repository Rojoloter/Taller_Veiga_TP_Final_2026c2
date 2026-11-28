#include "zone_io.h"

#include <cstdint>
#include <stdexcept>
#include <vector>

namespace {

// Último valor de cada enum de map.h. Si se agrega un tipo al final de alguno,
// hay que actualizarlo acá.
constexpr uint8_t LAST_ZONE_KIND = static_cast<uint8_t>(ZoneKind::CABIN);
constexpr uint8_t LAST_GROUND_TYPE = static_cast<uint8_t>(GroundType::WALL);
constexpr uint8_t LAST_OBJECT_TYPE = static_cast<uint8_t>(ObjectType::CABIN_EXIT);

}  // namespace

void put_zone(Encoder& message, const Zone& zone) {
    message.put_u8(static_cast<uint8_t>(zone.get_kind()))
            .put_u16(zone.get_width())
            .put_u16(zone.get_height());

    for (int16_t y = 0; y < zone.get_height(); ++y) {
        for (int16_t x = 0; x < zone.get_width(); ++x) {
            message.put_u8(static_cast<uint8_t>(zone.get_ground(x, y)));
        }
    }

    const std::vector<MapObject>& objects = zone.get_objects();
    message.put_u16(static_cast<uint16_t>(objects.size()));
    for (const MapObject& object: objects) {
        message.put_u8(static_cast<uint8_t>(object.type)).put_i16(object.x).put_i16(object.y);
    }
}

void put_zone_id(Encoder& message, ZoneId id) {
    message.put_u8(static_cast<uint8_t>(id.kind)).put_u8(id.level);
}

ZoneId recv_zone_id(Socket& socket) {
    const uint8_t kind = recv_u8(socket);
    const uint8_t level = recv_u8(socket);
    if (kind > LAST_ZONE_KIND) {
        throw std::runtime_error("tipo de zona inválido");
    }
    return ZoneId{static_cast<ZoneKind>(kind), level};
}

Zone recv_zone(Socket& socket) {
    const uint8_t kind = recv_u8(socket);
    const uint16_t width = recv_u16(socket);
    const uint16_t height = recv_u16(socket);
    if (kind > LAST_ZONE_KIND) {
        throw std::runtime_error("tipo de zona inválido");
    }
    Zone zone(static_cast<ZoneKind>(kind), width, height);

    for (int16_t y = 0; y < height; ++y) {
        for (int16_t x = 0; x < width; ++x) {
            const uint8_t ground = recv_u8(socket);
            if (ground > LAST_GROUND_TYPE) {
                throw std::runtime_error("tipo de suelo inválido");
            }
            zone.set_ground(x, y, static_cast<GroundType>(ground));
        }
    }

    const uint16_t count = recv_u16(socket);
    for (uint16_t i = 0; i < count; ++i) {
        const uint8_t type = recv_u8(socket);
        if (type > LAST_OBJECT_TYPE) {
            throw std::runtime_error("tipo de objeto inválido");
        }
        const int16_t x = recv_i16(socket);
        const int16_t y = recv_i16(socket);
        // add_object vuelve a aplicar las reglas de la zona (límites,
        // superposición, paredes...).
        zone.add_object({static_cast<ObjectType>(type), x, y});
    }
    return zone;
}
