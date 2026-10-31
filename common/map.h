#ifndef MAP_H
#define MAP_H

#include <cstdint>
#include <string>
#include <vector>

// Plano del mundo: cómo empieza el mapa
// Es solo datos

// Capa de suelo: qué hay en cada casilla.
enum class GroundType : uint8_t { GRASS, DIRT, WATER, STONE };

// Capa de objetos: lo que se coloca encima del suelo.
// TODO: agregar todos los objetos
enum class ObjectType : uint8_t {
    CABIN,
    MARKET,
    COMMUNITY_CENTER,
    PIERRE,
    MARNIE,
    CLINT,
    ROBIN,
    STAIRS,
    TREE,
    ROCK,
};

// Un objeto colocado en una casilla.
struct MapObject {
    ObjectType type;
    int16_t x;
    int16_t y;
};

// Una grilla: la granja, el pueblo o un nivel de la caverna.
class Zone {
    uint16_t width;
    uint16_t height;
    std::vector<GroundType> ground;
    std::vector<MapObject> objects;

    // devuelve true si la posición está dentro de la grilla
    bool in_bounds(int16_t x, int16_t y) const;
    // traduce una casilla (x, y) a su posición dentro del vector ground
    size_t index(int16_t x, int16_t y) const;

public:
    Zone(uint16_t width, uint16_t height);  // todo pasto, sin objetos

    uint16_t get_width() const;
    uint16_t get_height() const;

    GroundType get_ground(int16_t x, int16_t y) const;
    void set_ground(int16_t x, int16_t y, GroundType type);

    const std::vector<MapObject>& get_objects() const;

    // agrega un objeto en esa posición, si no hay otro ya
    void add_object(const MapObject& object);
    // quita el objeto en esa posición, si hay alguno
    void remove_object(int16_t x, int16_t y);
    // devuelve cuántos objetos de ese tipo hay en la zona
    size_t count(ObjectType type) const;
};

struct Map {
    std::string name;
    Zone farm;
    Zone town;
    std::vector<Zone> cave;  // la cueva tiene varios niveles
};

// Errores que hacen inválido el mapa (vacío = válido). Devuelve todos, no solo
// el primero, para que el editor los pueda mostrar juntos.
std::vector<std::string> validate(const Map& map);

#endif
