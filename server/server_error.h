#ifndef SERVER_ERROR_H
#define SERVER_ERROR_H
#include <stdexcept>
#include <string>

class ServerError: public std::runtime_error {
public:
    explicit ServerError(const std::string& msg): std::runtime_error(msg) {}
};

class GameFullError: public ServerError {
public:
    GameFullError(): ServerError("Error: partida completa") {}
};

class GameNotFoundError: public ServerError {
public:
    GameNotFoundError(): ServerError("Error: partida no encontrada") {}
};

class GameAlreadyExistsError: public ServerError {
public:
    GameAlreadyExistsError(): ServerError("Error: ya existe una partida con ese nombre") {}
};

class ClientAlreadyInGameError: public ServerError {
public:
    ClientAlreadyInGameError(): ServerError("Error: el jugador ya pertenece a la partida") {}
};

class ClientNotInGameError: public ServerError {
public:
    ClientNotInGameError(): ServerError("Error: el jugador no pertenece a la partida") {}
};

class InvalidNameLenError: public ServerError {
public:
    InvalidNameLenError(): ServerError("Error: el nombre de una partida no puede ser 0") {}
};

class ClientDisconnectError: public std::runtime_error {
public:
    ClientDisconnectError(): std::runtime_error("El cliente cerró la conexión") {}
};

class GameLogicError: public std::logic_error {
public:
    explicit GameLogicError(const std::string& msg): std::logic_error(msg) {}
};

class InvalidMovementError: public GameLogicError {
public:
    InvalidMovementError(): GameLogicError("Error: movimiento inválido") {}
};

class InvalidEventError: public GameLogicError {
public:
    InvalidEventError(): GameLogicError("Error: evento inválido") {}
};

class InvalidOperationError: public GameLogicError {
public:
    InvalidOperationError(): GameLogicError("Error: operación inválida") {}
};



#endif
