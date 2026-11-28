#ifndef SERVER_ERROR_H
#define SERVER_ERROR_H

#include <stdexcept>
#include <string>

// Errores por un pedido del cliente que no se puede cumplir (partida llena,
// código inexistente...). En el lobby, su mensaje se le manda al cliente.
class ServerError: public std::runtime_error {
public:
    explicit ServerError(const std::string& msg): std::runtime_error(msg) {}
};

class GameFullError: public ServerError {
public:
    GameFullError(): ServerError("Error: partida completa") {}
};

class GameNotMultiplayerError: public ServerError {
public:
    GameNotMultiplayerError(): ServerError("Error: la partida no es multijugador") {}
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

class InvalidMapError: public ServerError {
public:
    InvalidMapError(): ServerError("Error: El mapa de la partida no es válido") {}
};

// Errores por un mensaje o estado inválido.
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

class InvalidTimeError: public GameLogicError {
public:
    InvalidTimeError(): GameLogicError("Error: tiempo inválido") {}
};

class InvalidHpError: public GameLogicError {
public:
    InvalidHpError(): GameLogicError("Error: HP inválido") {}
};

class InvalidSpeedError: public GameLogicError {
public:
    InvalidSpeedError(): GameLogicError("Error: Velocidad inválida") {}
};

class InvalidEnergyError: public GameLogicError {
public:
    InvalidEnergyError(): GameLogicError("Error: Energía inválida") {}
};

class InvalidGoldError: public GameLogicError {
public:
    InvalidGoldError(): GameLogicError("Error: Cantidad de oro inválida") {}
};

class InsufficientGoldError: public GameLogicError {
public:
    InsufficientGoldError(): GameLogicError("Error: Oro insuficiente") {}
};

// Errores de enemigos

class InvalidVampireTypeError: public GameLogicError {
public:
    InvalidVampireTypeError(): GameLogicError("Error: Tipo de vampiro inválido") {}
};

class InvalidFlameTypeError: public GameLogicError {
public:
    InvalidFlameTypeError(): GameLogicError("Error: Tipo de flama inválida") {}
};

class EnemyNotDeadError: public GameLogicError {
public:
    EnemyNotDeadError(): GameLogicError("Error: El enemigo no está muerto") {}
};

class InvalidPositionError: public GameLogicError {
public:
    InvalidPositionError(): GameLogicError("Error: posición inválida") {}
};

class InvalidDirectionError: public GameLogicError {
public:
    InvalidDirectionError(): GameLogicError("Error: dirección inválida") {}
};

class InvalidAttackRangeError: public GameLogicError {
public:
    InvalidAttackRangeError(): GameLogicError("Error: Rango de ataque inválido") {}
};

class InvalidGroupIDError: public GameLogicError {
public:
    InvalidGroupIDError(): GameLogicError("Error: El ID del grupo de enemigos es inválido") {}
};

// Errores de granja y minas

class InvalidCropError: public GameLogicError {
public:
    InvalidCropError(): GameLogicError("Error: cultivo inválido") {}
};

class InvalidMineralError: public GameLogicError {
public:
    InvalidMineralError(): GameLogicError("Error: mineral inválido") {}
};

class RockNotMinedError: public GameLogicError {
public:
    RockNotMinedError(): GameLogicError("Error: el mineral no terminó de minarse") {}
};

class MineLevelNotExistentError: public GameLogicError {
public:
    MineLevelNotExistentError(): GameLogicError("Error: la sala de la mina no existe") {}
};

class MaxLevelsError: public GameLogicError {
public:
    MaxLevelsError(): GameLogicError("Error: ya se tienen 10 niveles en la mina") {}
};

class GoldBeforeLevelFiveError: public GameLogicError {
public:
    GoldBeforeLevelFiveError(): GameLogicError("Error: no puede haber oro antes de la sala 5") {}
};

class MaxAnimalsError: public GameLogicError {
public:
    MaxAnimalsError(): GameLogicError("Error: se llegó a la capacidad de animales máxima") {}
};

class PlayerAlreadyHasBedError: public GameLogicError {
public:
    PlayerAlreadyHasBedError(): GameLogicError("Error: este jugador ya tiene cama en la cabaña") {}
};

class OccupiedPositionError: public GameLogicError {
public:
    OccupiedPositionError():
            GameLogicError("Error: se intentó colocar un objeto en una posicion ocupada") {}
};

class RoomAlreadyHasSkullError: public GameLogicError {
public:
        RoomAlreadyHasSkullError(): GameLogicError("Error: la sala ya tiene una calavera") {}
 };

// Errores de inventario e items

class InvalidQuantityError: public GameLogicError {
public:
    InvalidQuantityError(): GameLogicError("Error: la cantidad de items es inválida") {}
};

class EmptySlotError: public GameLogicError {
public:
    EmptySlotError(): GameLogicError("Error: el slot está vacío") {}
};

class InsufficientItemsError: public GameLogicError {
public:
    InsufficientItemsError(): GameLogicError("Error: no hay suficientes items para borrar") {}
};

class FullInventoryError: public GameLogicError {
public:
    FullInventoryError(): GameLogicError("Error: el inventario está lleno") {}
};

class InvalidItemError: public GameLogicError {
public:
    InvalidItemError(): GameLogicError("Error: Item inválido") {}
};

class SameInventoryError: public GameLogicError {
public:
    SameInventoryError(): GameLogicError("Error: No se puede transferir al mismo inventario") {}
};

class InvalidIndexError: public GameLogicError {
public:
    InvalidIndexError(): GameLogicError("Error: se intentó acceder a un animal inexistente") {}
};

class ProductNotOfferedError: public GameLogicError {
public:
    ProductNotOfferedError(): GameLogicError("Error: no se ofrece ese producto en el catálogo") {}
};

class UnsellableItemError: public GameLogicError {
public:
    UnsellableItemError(): GameLogicError("Error: no se puede vender este item") {}
};

class InvalidCommunitySetError: public GameLogicError {
public:
    InvalidCommunitySetError(): GameLogicError("Error: set del centro comunitario inválido") {}
};

class CommunitySetNotCompleteError: public GameLogicError {
public:
    CommunitySetNotCompleteError(): GameLogicError("Error: el set todavía no está completo") {}
};

class RewardAlreadyGrantedError: public GameLogicError {
public:
    RewardAlreadyGrantedError(): GameLogicError("Error: el jugador ya recibió esta recompensa") {}
};

class InvalidGiftError: public GameLogicError {
public:
    InvalidGiftError(): GameLogicError("Error: el regalo es inválido") {}
};

//Errores de guardado
class SaveFileError : public ServerError {
public:
    explicit SaveFileError(const std::string& message): ServerError(message) {}
};

#endif
