#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <cstdint>

#include "socket.h"

class Protocol {
protected:
    Socket socket;

public:
    explicit Protocol(Socket skt);

    // Indica si algún extremo (envío o recepción) del socket está cerrado.
    bool is_closed() const;

    // Cierra la conexión de este extremo (shutdown + close del socket).
    void stop();

    Protocol(const Protocol&) = delete;
    Protocol& operator=(const Protocol&) = delete;

    virtual ~Protocol() = default;
};


//Para la demo, con implementacion minimas para cliente-servidor. 
//Despues se agregaran más valores e informacion para lo que sigue del juego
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
 * Mensajes que viajan del cliente al servidor.
 * */
enum class Operation : uint8_t {
    JOIN = 1,  // El cliente quiere unirse a la partida.
    MOVE = 2,  // El cliente quiere moverse en una dirección.
};

struct MoveCommand {
    Direction dir;
};

enum class Event : uint8_t {
    PLAYER_JOINED = 1,
    PLAYER_MOVED = 2,
    PLAYER_LEFT = 3,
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

#endif
