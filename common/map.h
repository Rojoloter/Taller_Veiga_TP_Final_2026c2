#ifndef MAP_H
#define MAP_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// Plano del mundo: cómo empieza el mapa
// Es solo datos

constexpr size_t CAVE_LEVELS = 10;

constexpr uint16_t CABIN_INTERIOR_WIDTH = 15;
constexpr uint16_t CABIN_INTERIOR_HEIGHT = 15;
constexpr int16_t CABIN_DOOR_COLUMN = 3;

// Capa de suelo: qué hay en cada casilla.
enum class GroundType : uint8_t { GRASS, DIRT, WATER, STONE, PATH, WALL };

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
    FARM_GATE,      // granja -> pueblo
    TOWN_GATE,      // pueblo -> granja
    MINE_ENTRANCE,  // pueblo -> nivel 1 de la mazmorra
    CAVE_EXIT,      // cualquier nivel -> pueblo
    SPIKES,
    FLAMETHROWER,
    ENEMY_SPAWN,
    ORE_SPAWN,
    CABIN_EXIT,
};

// Qué parte del mundo es una zona.
enum class ZoneKind : uint8_t { FARM, TOWN, CAVE, CABIN };

// Suelo con el que arranca una zona
GroundType default_ground(ZoneKind kind);

// Casillas que ocupa un objeto.
struct ObjectSize {
    uint8_t width;
    uint8_t height;
};

// Reglas de cada tipo de objeto.
ObjectSize object_size(ObjectType type);
bool allowed_in(ObjectType type, ZoneKind kind);
size_t max_count(ObjectType type);
bool is_walkable(GroundType ground);
bool blocks_movement(ObjectType type);

// Un objeto colocado en la grilla. La posición es la esquina superior izquierda.
struct MapObject {
    ObjectType type;
    int16_t x;
    int16_t y;
};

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

struct Map {
    std::string name;
    Zone farm;
    Zone town;
    std::vector<Zone> cave;  // la cueva tiene varios niveles
    Zone cabin = cabin_interior(CABIN_INTERIOR_WIDTH, CABIN_INTERIOR_HEIGHT); // mismo en todos los mapas
};

// Para identificar en que zona estamos
struct ZoneId {
    ZoneKind kind;
    uint8_t level = 0;  // Solo importa en la caverna.

    // Escrito a mano: g++ 9 no soporta `= default` en comparaciones.
    bool operator==(const ZoneId& otra) const { return kind == otra.kind && level == otra.level; }
};

// La zona del mapa
const Zone& get_zone(const Map& map, ZoneId id);

// Si se puede tratar la tierra en esa baldosa (para cultivar): solo en la
// granja, sobre pasto o tierra y sin objetos encima. Fuera de la zona da false.
bool can_till(const Zone& zone, int16_t x, int16_t y);

// A dónde lleva pisar una salida.
struct ExitDestination {
    ZoneId zone;         // zona a la que se pasa
    ObjectType arrival;  // objeto de esa zona sobre el que aparecer
};

std::optional<ExitDestination> exit_destination(ObjectType type, ZoneId from);

// Una de las reglas que tiene que cumplir el mapa.
struct ValidationCheck {
    std::string label;  // qué se revisa
    std::string error;  // mensaje si no se cumple; vacío si se cumple
    bool ok() const { return error.empty(); }
};

// Todas las reglas del mapa, cumplidas o no (para mostrarlas como checklist).
std::vector<ValidationCheck> check_map(const Map& map);
// Errores que hacen inválido el mapa (vacío = válido). Devuelve todos, no solo
// el primero, para que el editor los pueda mostrar juntos.
std::vector<std::string> validate(const Map& map);

#endif
