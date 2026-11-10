#ifndef MESSAGE_H
#define MESSAGE_H

#include <cstdint>
#include <string>
#include <variant>

#include "map.h"

// Mensajes entre cliente y servidor.
//
// Cada mensaje es un struct con solo los datos que necesita. Los mensajes de
// cada dirección y fase se agrupan en un std::variant, que es el tipo que
// viaja por las colas (Queue<T> admite un único tipo).
//
// En el socket cada mensaje viaja como [opcode u8][campos...] (ver byte_io.h).
//
// Para agregar un mensaje: sumar su opcode al enum, definir su struct, sumarlo
// al variant que corresponda y serializarlo en ClientProtocol/ServerProtocol.

using PlayerId = uint8_t;
using HairstyleId = uint8_t;
enum class Direction : uint8_t {
    UP = 0,
    DOWN = 1,
    LEFT = 2,
    RIGHT = 3,
};

// Posición en baldosas (no en píxeles): el cliente la convierte al dibujar.
struct Position {
    int16_t x;
    int16_t y;
};


/*
 * Cliente -> Servidor
 * */
enum class Operation : uint8_t {
    JOIN = 1,    // El cliente quiere unirse a una partida existente.
    MOVE = 2,    // El cliente quiere moverse en una dirección.
    CREATE = 3,  // El cliente quiere crear una partida nueva.
};

// Lobby: unirse a una partida con su código de invitación.
struct JoinCommand {
    std::string inv_code;
    std::string player_name;
    HairstyleId hairstyle;
};

// Lobby: crear una partida. El código de invitación lo genera el server y
// llega en el JoinedEvent.
struct CreateCommand {
    std::string game_name;
    std::string player_name;
    HairstyleId hairstyle;
};

struct MoveCommand {
    Direction dir;
};

struct DisconnectCommand {};

using ClientMessage = std::variant<JoinCommand, MoveCommand, DisconnectCommand>;

/*
 * Lo que el cliente puede mandar durante el lobby. El lobby es sincrónico
 * (mandar y esperar la respuesta, sin Sender/Receiver), así que estos
 * mensajes no pasan por las colas y van en su propio variant.
 * */
using LobbyCommand = std::variant<CreateCommand, JoinCommand>;

/*
 * Lo que el Receiver de cada cliente empuja a la cola compartida del game
 * loop. El `id` no viaja por el socket: lo completa el server según de qué
 * conexión vino el mensaje.
 * */
struct PlayerCommand {
    PlayerId id;
    ClientMessage msg;
};


/*
 * Servidor -> Cliente
 * */
enum class Event : uint8_t {
    PLAYER_JOINED = 1,
    PLAYER_MOVED = 2,
    PLAYER_LEFT = 3,
    // 4 queda reservado: era YOUR_ID. El id del jugador ahora llega en JOINED.
    JOINED = 5,       // Lobby: el cliente entró a la partida.
    LOBBY_ERROR = 6,  // Lobby: no se pudo crear o unirse.
    ZONE = 7, // La zona del mapa donde esta el jugador
};

struct PlayerJoinedEvent {
    PlayerId id;
    Position pos;
    HairstyleId hairstyle;
};

struct PlayerMovedEvent {
    PlayerId id;
    Position pos;
};

struct PlayerLeftEvent {
    PlayerId id;
};

struct ZoneEvent {
    Zone zone;
};

/*
 * Lo que el game loop empuja a la cola de salida de cada cliente, y lo que
 * el cliente saca de su cola de entrada para dibujar.
 * */
using ServerMessage = std::variant<PlayerJoinedEvent, PlayerMovedEvent, PlayerLeftEvent, ZoneEvent>;

// Lobby: respuesta a un CreateCommand o JoinCommand exitoso.
struct JoinedEvent {
    PlayerId id;           // El id del jugador dentro de la partida.
    std::string inv_code;  // Código de invitación, para mostrarlo y compartirlo.
};

// Lobby: respuesta a un CreateCommand o JoinCommand que falló (código
// inexistente, partida llena...).
struct LobbyErrorEvent {
    std::string reason;
};

/*
 * Lo que el server responde durante el lobby (ver LobbyCommand).
 * */
using LobbyResponse = std::variant<JoinedEvent, LobbyErrorEvent>;

#endif
