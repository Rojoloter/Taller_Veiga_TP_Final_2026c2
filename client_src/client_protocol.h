#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H
#include <cstdint>
#include <string>
#include <vector>

#include "../common_src/protocol.h"

struct GameInfo {
    std::string name;
    uint8_t current_players;
    uint8_t max_players;
};

class ClientProtocol : public Protocol {
public:
    // Hereda constructores de Protocol
    using Protocol::Protocol;

    // Manda el mensaje de listar al server
    void send_list();

    // Manda el mensaje de crear una nueva partida al server
    void send_create(PetType pet, uint8_t max_players, const std::string& game_name);

    // Manda el mensaje de unirse a una partida al server
    void send_join(PetType pet, const std::string& game_name);

    // Recibe la respuesta del server indicando si el comando se ejecutó correctamente
    uint8_t receive_response();

    // Recibe la info de todos los juegos en el server
    // y devuelve un vector de informacion de los juegos
    std::vector<GameInfo> receive_list();
};


#endif
