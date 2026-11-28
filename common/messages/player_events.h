#ifndef MESSAGES_PLAYER_EVENTS_H
#define MESSAGES_PLAYER_EVENTS_H

#include <string>

#include "../map/zone.h"

#include "types.h"

// Servidor -> Cliente: lo que pasa con los jugadores (dónde están, cómo están,
// su inventario, el chat y los regalos).

// De dónde viene un mensaje del chat, para que el cliente lo muestre distinto.
enum class ChatKind : uint8_t {
    PUBLIC,    // de un jugador, a todos
    PRIVATE,   // de un jugador, solo a mí
    MERCHANT,  // respuesta de un comerciante
    SYSTEM,    // avisos del juego
};

struct ChatMessageEvent {
    ChatKind kind;
    std::string from;  // jugador o comerciante; vacío en SYSTEM
    std::string text;
};

// Otro jugador me ofrece un regalo. Se muestra un cartel para aceptarlo o
// rechazarlo (AnswerGiftCommand). Hay uno pendiente a la vez por jugador.
struct GiftOfferedEvent {
    PlayerId from;
    std::string from_name;  // Para el cartel ("Ana te quiere regalar...").
    ItemType item;
    uint8_t quantity;
    ItemQuality quality;
};

// El regalo que me ofrecían ya no se puede aceptar (el que lo ofrecía se fue):
// se cierra el cartel. Al responder no llega: el cliente lo cierra solo.
struct GiftClosedEvent {};

// Cómo está un jugador, para dibujarlo. No es PLAYER_STATUS (la vida y la
// energía, que solo le llegan a cada uno): esto lo ven todos.
// EXHAUSTED: con 10% de energía o menos camina a la mitad de velocidad (ver
// common/game/walking.h). Más adelante: SLEEPING, cuando se pueda dormir en la cama.
enum class PlayerCondition : uint8_t { AWAKE = 0, UNCONSCIOUS = 1, EXHAUSTED = 2 };

// La posición de un jugador viaja con su zona: el server manda las de todos,
// y cada cliente dibuja solo a los que están en su misma zona.
struct PlayerJoinedEvent {
    PlayerId id;
    Position pos;
    ZoneId zone;
    HairstyleId hairstyle;
    // Así el que entra ve desmayado a quien ya lo estaba.
    PlayerCondition condition = PlayerCondition::AWAKE;
};

// Un jugador usó una herramienta sobre una baldosa. Se manda a todos cada vez
// que se usa, aunque no cambie nada en el mundo (pegarle al aire, regar tierra
// seca), así todos ven la misma animación. Va el objeto y no la animación: el
// cliente decide cómo dibujarlo. El que la usó ya la animó al hacer click y lo
// ignora.
struct PlayerActionEvent {
    PlayerId id;
    ItemType item;
    Position target;  // Hacia dónde mira el personaje.
};

// Un jugador cambió de condición (se desmayó, o se recuperó al empezar el día).
// Se manda a todos, solo cuando cambia; también al propio jugador.
struct PlayerConditionEvent {
    PlayerId id;
    PlayerCondition condition;
};

struct PlayerMovedEvent {
    PlayerId id;
    Position pos;
    ZoneId zone;
};

struct PlayerLeftEvent {
    PlayerId id;
};

struct InventoryUpdatedEvent {
    Inventory inventory_slots;
};

struct PlayerStatusEvent {
    uint16_t health;
    uint16_t max_health;
    uint16_t energy;
    uint16_t max_energy;
    uint32_t gold = 0;
};

#endif
