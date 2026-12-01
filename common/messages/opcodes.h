#ifndef MESSAGES_OPCODES_H
#define MESSAGES_OPCODES_H

#include <cstdint>

// Mensajes entre cliente y servidor.
//
// Cada mensaje es un struct con solo los datos que necesita. Los mensajes de
// cada dirección y fase se agrupan en un std::variant, que es el tipo que
// viaja por las colas (Queue<T> admite un único tipo).
//
// En el socket cada mensaje viaja como [opcode u8][campos...] (ver network/byte_io.h).
//
// Para agregar un mensaje: sumar su opcode al enum, definir su struct, sumarlo
// al variant que corresponda y serializarlo en ClientProtocol/ServerProtocol.

/*
 * Cliente -> Servidor
 * */
enum class Operation : uint8_t {
    JOIN = 1,    // El cliente quiere unirse a una partida existente.
    MOVE = 2,    // El cliente quiere moverse en una dirección.
    CREATE = 3,  // El cliente quiere crear una partida nueva.
    CONFIRM_NEXT_DAY = 4,
    USE_ITEM = 5,           // El cliente usa el objeto de un slot sobre una baldosa.
    INTERACT = 6,           // Clic sobre una baldosa sin usar un objeto.
    CHAT = 7,               // Un mensaje de chat (o un /comando).
    OFFER_GIFT = 8,         // Ofrecerle a otro jugador el objeto de un slot.
    ANSWER_GIFT = 9,        // Aceptar o rechazar el regalo que me ofrecieron.
    CHEST_MOVE = 10,        // Pasar un objeto entre mi inventario y el cofre abierto.
    CLOSE_CHEST = 11,       // Cerrar el cofre abierto.
    LIST_MAPS = 12,         // Lobby: pedir los mapas con los que se puede crear una partida.
    LIST_SAVED_GAMES = 13,  // Lobby: preguntar cuáles de mis partidas anotadas siguen existiendo.
    ENABLE_MULTIPLAYER = 14,  // Habilitar el multiplayer.
};

/*
 * Servidor -> Cliente
 * */
enum class Event : uint8_t {
    PLAYER_JOINED = 1,
    PLAYER_MOVED = 2,
    PLAYER_LEFT = 3,
    JOINED = 4,
    LOBBY_ERROR = 5,
    TIME_UPDATED = 6,
    INVENTORY_UPDATED = 7,
    DAY_ENDED = 8,
    NEW_DAY = 9,
    ZONE = 10,  // La zona del mapa donde está el jugador (al entrar y al cambiar de zona).
    SOIL_UPDATED = 11,
    CHAT_MESSAGE = 12,   // Un mensaje para mostrar en el chat.
    PLAYER_STATUS = 13,  // Vida y energía de mi jugador.
    WORLD_MAP = 14,      // La granja y el pueblo enteros, para el mapa general (al entrar).
    ANIMALS = 15,        // Los animales de la granja (al entrar y cada vez que cambian).
    FURNITURE = 16,      // Los muebles (granja y cabaña): al entrar y al colocar uno.
    PLAYER_ACTION = 17,  // Un jugador usó una herramienta (para animarlo en todos los clientes).
    PLAYER_CONDITION = 18,  // Un jugador se desmayó o se recuperó.
    GIFT_OFFERED = 19,      // Otro jugador me ofrece un regalo: aceptar o rechazar.
    GIFT_CLOSED = 20,       // El regalo que me ofrecían ya no está (el otro se fue).
    ROCKS = 21,             // Las rocas de un nivel de la mina (al entrar y al romperse una).
    ENEMIES = 22,           // Los enemigos de un nivel de la mina (al entrar y cuando cambian).
    CHEST_CONTENTS = 23,    // El contenido del cofre que tengo abierto (al abrirlo y al cambiar).
    CHEST_CLOSED = 24,      // Se cerró el cofre que tenía abierto (me alejé).
    LOOT = 25,              // El loot en el piso de un nivel de la mina.
    GAME_COMPLETED = 26,    // Se completaron los cinco sets del centro comunitario.
    FLAMES = 27,            // Las llamas de un nivel de la mina (al aparecer, moverse o apagarse).
    MINE_CHESTS = 28,  // Los cofres abandonados de un nivel de la mina (al entrar y al abrir uno).
    BLOOD = 29,        // Las manchas de sangre de un nivel de la mina (al caer y al secarse).
    MAPS = 30,         // Lobby: los mapas con los que se puede crear una partida.
    SAVED_GAMES = 31,  // Lobby: de las partidas que preguntó el cliente, las que existen.
};

#endif
