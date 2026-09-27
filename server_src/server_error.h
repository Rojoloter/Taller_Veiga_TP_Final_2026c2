#ifndef SERVER_ERROR_H
#define SERVER_ERROR_H
#include <stdexcept>
#include <string>

class ServerError : public std::logic_error {
public:
    explicit ServerError(const std::string& msg) : std::logic_error(msg) {}
};

class GameFullError : public ServerError {
public:
    GameFullError() : ServerError("Error: partida completa") {}
};

class GameNotFoundError : public ServerError {
public:
    GameNotFoundError() : ServerError("Error: partida no encontrada") {}
};

class GameAlreadyExistsError : public ServerError {
public:
    GameAlreadyExistsError() : ServerError("Error: ya existe una partida con ese nombre") {}
};

class ClientDisconnectError : public std::runtime_error {
public:
    ClientDisconnectError() : std::runtime_error("El cliente cerró la conexión") {}
};


#endif
