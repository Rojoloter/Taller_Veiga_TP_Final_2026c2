#ifndef MESSAGES_WORLD_EVENTS_H
#define MESSAGES_WORLD_EVENTS_H

#include <cstdint>
#include <vector>

#include "../game/crop_type.h"
#include "../map/zone.h"

#include "types.h"

// Servidor -> Cliente: el mundo fuera de la mina (el reloj, el mapa, la granja
// con sus animales, muebles, cultivos y cofres) y el fin del juego.

struct TimeUpdatedEvent {
    uint16_t day;
    uint16_t minute_of_day;
};

enum class DayEndReason : uint8_t { CLOCK = 0, ALL_UNCONSCIOUS = 1 };

// El contenido del cofre que tengo abierto. Llega al abrirlo y cada vez que
// cambia (lo cambié yo u otro jugador que lo tiene abierto).
struct ChestContentsEvent {
    ChestContents contents;
};

// El cofre que tenía abierto se cerró (me alejé o cambié de zona): se cierra el panel.
struct ChestClosedEvent {};

// Terminó el día: el server espera que cada jugador confirme (ConfirmNextDayCommand).
struct DayEndedEvent {
    int dia;
    DayEndReason reason;
};

struct NewDayEvent {
    int dia;
};

struct ZoneEvent {
    Zone zone;
};

// El mapa general del juego: la granja y el pueblo completos, para mostrarlos
// en el mapa (tecla M) aunque el jugador esté en otra zona. Se manda una vez,
// al entrar a la partida. La mazmorra no se dibuja en el mapa: se marca su
// entrada, en el pueblo.
struct WorldMapEvent {
    Zone farm;
    Zone town;
};

enum class AnimalKind : uint8_t { COW = 0, CHICKEN = 1 };

// Un animal de la granja. El id es estable: no cambia aunque se vendan otros.
// has_product: la vaca se puede ordeñar, o la gallina tiene huevos.
struct AnimalInfo {
    uint16_t id;
    AnimalKind kind;
    Position pos;
    bool has_product;
};

// Todos los animales de la granja (son pocos: 5 vacas y 10 gallinas como mucho).
// Se manda entero al entrar a la partida y cada vez que algo cambia: se compra
// o vende un animal, uno queda listo o se recolecta su producto.
struct AnimalsEvent {
    std::vector<AnimalInfo> animals;
};

// Un mueble colocado. zone: FARM (afuera) o CABIN (adentro de la cabaña);
// el cliente dibuja solo los de la zona donde está.
struct FurnitureInfo {
    ItemType type;
    Position pos;  // esquina superior izquierda
    ZoneKind zone = ZoneKind::FARM;
};

// Todos los muebles (de la granja y de la cabaña). Se manda entero, como los animales.
struct FurnitureEvent {
    std::vector<FurnitureInfo> furniture;
};

struct SoilUpdatedEvent {
    Position pos;
    bool treated;  // tierra tratada (arada)
    bool has_crop;
    bool needs_watering;
    bool ready;
    CropType crop = CropType::STRAWBERRY;
};

// Se completaron los cinco sets del centro comunitario: se terminó el juego.
// Se manda una sola vez, a todos; la partida sigue (se puede seguir jugando).
struct GameCompletedEvent {};

#endif
