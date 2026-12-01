#ifndef MESSAGES_COMMANDS_H
#define MESSAGES_COMMANDS_H

#include <string>
#include <variant>

#include "lobby.h"
#include "types.h"

// Cliente -> Servidor, durante la partida: lo que el jugador quiere hacer.

struct MoveCommand {
    Direction dir;
};
struct ConfirmNextDayCommand {};
struct DisconnectCommand {};

struct UseItemCommand {
    uint8_t slot;
    Position target;  // baldosa a la que apuntó, en la zona donde está el jugador
};

struct InteractCommand {
    Position target;
};

struct ChatCommand {
    std::string text;
};

// Ofrecerle a `receiver` `quantity` unidades del objeto del slot (click sobre
// el otro jugador con el objeto elegido). Al otro le llega un GIFT_OFFERED.
struct OfferGiftCommand {
    uint8_t slot;
    PlayerId receiver;
    uint8_t quantity;
};

// La respuesta al regalo pendiente que me ofrecieron (hay uno solo a la vez).
struct AnswerGiftCommand {
    bool accept;
};

// Pasar un objeto entre mi inventario y el cofre que tengo abierto (el cofre
// se abre con un INTERACT sobre él). `to_chest`: guardar (de mi inventario,
// slot 0-8, al cofre) o retirar (del cofre, slot 0-29, a mi inventario).
struct ChestMoveCommand {
    bool to_chest;
    uint8_t slot;
    uint8_t quantity;
};

// Cerrar el cofre que tengo abierto.
struct CloseChestCommand {};

// Abrir la partida para que se unan otros personajes con el código (botón
// "Código Multiplayer" de la configuración).
struct EnableMultiplayerCommand {};

using ClientMessage = std::variant<JoinCommand, MoveCommand, ConfirmNextDayCommand,
                                   DisconnectCommand, UseItemCommand, InteractCommand, ChatCommand,
                                   OfferGiftCommand, AnswerGiftCommand, ChestMoveCommand,
                                   CloseChestCommand, EnableMultiplayerCommand>;

/*
 * Lo que el Receiver de cada cliente empuja a la cola compartida del game
 * loop. El `id` no viaja por el socket: lo completa el server según de qué
 * conexión vino el mensaje.
 * */
struct PlayerCommand {
    PlayerId id;
    ClientMessage msg;
};

#endif
