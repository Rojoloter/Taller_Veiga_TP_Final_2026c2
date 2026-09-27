#ifndef SERVER_PROTOCOL_H
#define SERVER_PROTOCOL_H
#include <cstdint>
#include <string>
#include <vector>

#include "../common_src/protocol.h"

#include "game.h"

struct Command {
    Operation operation;
    PetType pet;
    uint8_t max_players;
    std::string game_name;
};

class ServerProtocol: public Protocol {

    // Método privado que usa receive_command_from_client para armar el struct Command
    Command build_command(uint8_t op);

    std::string receive_game_name();

public:
    // Hereda los constructores de la clase padre
    using Protocol::Protocol;

    // Lee el comando enviado desde el cliente y arma el struct Command
    Command receive_command_from_client();

    // Manda la respuesta al cliente, usado si el cliente quiere unirse o crear partida
    void send_response_to_client(uint8_t status_code);

    // Manda la lista de juegos al cliente
    void send_list(const std::vector<Game>& games);

    // Cierra el socket
    void stop();
};


#endif
