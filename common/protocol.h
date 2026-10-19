#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <cstdint>
#include <variant>

#include "socket.h"

class Protocol {
protected:
    Socket socket;

public:
    explicit Protocol(Socket skt);

    // Indica si algún extremo (envío o recepción) del socket está cerrado.
    bool is_closed() const;

    // Corta la conexión (shutdown) y desbloquea a quien esté en recv/send.
    // No libera el fd: eso lo hace el destructor. Se puede llamar más de
    // una vez y desde otro hilo.
    void stop();

    Protocol(const Protocol&) = delete;
    Protocol& operator=(const Protocol&) = delete;

    virtual ~Protocol() = default;
};


// Formas de mensajes Cliente - Servidor
using PlayerId = uint8_t;

enum class Direction : uint8_t {
    UP = 0,
    DOWN = 1,
    LEFT = 2,
    RIGHT = 3,
};

struct Position {
    int16_t x;
    int16_t y;
};


/*
 * Cliente -> Servidor
 * */
enum class Operation : uint8_t {
    JOIN = 1,  // El cliente quiere unirse a la partida.
    MOVE = 2,  // El cliente quiere moverse en una dirección.
};

struct JoinCommand {};

struct MoveCommand {
    Direction dir;
};

struct DisconnectCommand {};

using ClientMessage = std::variant<JoinCommand, MoveCommand, DisconnectCommand>;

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
    YOUR_ID = 4,  // Le dice al cliente cuál de los jugadores es él.
};

struct PlayerJoinedEvent {
    PlayerId id;
    Position pos;
};

struct PlayerMovedEvent {
    PlayerId id;
    Position pos;
};

struct PlayerLeftEvent {
    PlayerId id;
};

struct YourIdEvent {
    PlayerId id;
};

/*
 * Lo que el game loop empuja a la cola de salida de cada cliente, y lo que
 * el cliente saca de su cola de entrada para dibujar.
 * */
using ServerMessage =
        std::variant<PlayerJoinedEvent, PlayerMovedEvent, PlayerLeftEvent, YourIdEvent>;

#endif
