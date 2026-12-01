#ifndef ZONE_H
#define ZONE_H

#include <cstdint>
#include <optional>
#include <vector>

#include "map_objects.h"

constexpr uint16_t CABIN_INTERIOR_WIDTH = 15;
constexpr uint16_t CABIN_INTERIOR_HEIGHT = 15;
constexpr int16_t CABIN_DOOR_COLUMN = 3;

// Una grilla: la granja, el pueblo o un nivel de la caverna.
class Zone {
    ZoneKind kind;
    uint16_t width;
    uint16_t height;
    std::vector<GroundType> ground;
    std::vector<MapObject> objects;

    // devuelve true si la posición está dentro de la grilla
    bool in_bounds(int16_t x, int16_t y) const;
    // traduce una casilla (x, y) a su posición dentro del vector ground
    size_t index(int16_t x, int16_t y) const;

public:
    Zone(ZoneKind kind, uint16_t width, uint16_t height);

    ZoneKind get_kind() const;
    uint16_t get_width() const;
    uint16_t get_height() const;

    GroundType get_ground(int16_t x, int16_t y) const;
    void set_ground(int16_t x, int16_t y, GroundType type);
    // Pinta toda la zona con un tipo de suelo. Los objetos no cambian.
    void fill(GroundType type);

    const std::vector<MapObject>& get_objects() const;

    // agrega un objeto en esa posición, si no hay otro ya
    void add_object(const MapObject& object);
    // quita el objeto en esa posición, si hay alguno
    void remove_object(int16_t x, int16_t y);
    // devuelve cuántos objetos de ese tipo hay en la zona
    size_t count(ObjectType type) const;
    // El objeto que ocupa la casilla (x, y), si hay alguno.
    std::optional<MapObject> object_at(int16_t x, int16_t y) const;
    // Cambia el tamaño. El suelo que queda adentro se conserva.
    // Lanza si algún objeto quedaría afuera: hay que moverlo o borrarlo antes.
    void resize(uint16_t new_width, uint16_t new_height);
    // Si un jugador puede pararse en la baldosa: dentro de la zona, con suelo
    // caminable y sin un objeto que bloquee. Fuera de la zona da false.
    bool can_walk(int16_t x, int16_t y) const;
    // El primer objeto de ese tipo, o nullopt si no hay ninguno.
    std::optional<MapObject> find_object(ObjectType type) const;
};

// El interior de la cabaña: paredes alrededor, piso adentro y la salida
Zone cabin_interior(uint16_t width, uint16_t height);

// Para identificar en que zona estamos
struct ZoneId {
    ZoneKind kind;
    uint8_t level = 0;  // Solo importa en la caverna.

    // Escrito a mano: g++ 9 no soporta `= default` en comparaciones.
    bool operator==(const ZoneId& otra) const { return kind == otra.kind && level == otra.level; }
};

// Si se puede tratar la tierra en esa baldosa (para cultivar): solo en la
// granja, sobre pasto o tierra y sin objetos encima. Fuera de la zona da false.
bool can_till(const Zone& zone, int16_t x, int16_t y);

#endif
