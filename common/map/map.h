#ifndef MAP_H
#define MAP_H

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "map_objects.h"
#include "zone.h"

// Plano del mundo: cómo empieza el mapa
// Es solo datos

constexpr size_t CAVE_LEVELS = 10;

struct Map {
    std::string name;
    Zone farm;
    Zone town;
    std::vector<Zone> cave;  // la cueva tiene varios niveles
    Zone cabin = cabin_interior(CABIN_INTERIOR_WIDTH,
                                CABIN_INTERIOR_HEIGHT);  // mismo en todos los mapas
};

// La zona del mapa
const Zone& get_zone(const Map& map, ZoneId id);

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
