#ifndef LOBBY_H
#define LOBBY_H

#include <string>

#include "../../common/message.h"
#include "../character/character.h"
#include "../network/client_protocol.h"

// Resultado de intentar entrar a una partida.
struct LobbyResult {
    bool ok;
    PlayerId mi_id;      // Válido si ok.
    std::string codigo;  // Para mostrarlo y compartirlo. Válido si ok.
    std::string error;   // Motivo que mandó el server, si !ok.
};

// Fase de lobby del cliente: crear o unirse a una partida.
// Es sincrónica: cada método manda el comando y se queda esperando la
// respuesta del server, sin hilos. Recién cuando el cliente entró a una
// partida se crea la Connection, que levanta ClientSender y ClientReceiver.
// Así nunca hay dos hilos usando el socket durante el lobby.
//
// No es dueña del protocolo: después del lobby lo sigue usando la Connection.
// No tiene interfaz: la ventana del lobby llama a estos métodos y muestra
// el resultado.
class Lobby {
    ClientProtocol& protocol;

    // Espera la respuesta del server y la traduce a LobbyResult.
    LobbyResult wait_response();

public:
    explicit Lobby(ClientProtocol& protocol);

    // Crea una partida nueva. Si sale bien, el server ya nos unió a ella.
    // Lanza ConnectionClosed si se pierde la conexión con el server.
    LobbyResult create_game(const std::string& nombre_partida, const Character& personaje);

    // Se une a una partida existente con su código de invitación.
    // Lanza ConnectionClosed si se pierde la conexión con el server.
    LobbyResult join_game(const std::string& codigo, const Character& personaje);

    Lobby(const Lobby&) = delete;
    Lobby& operator=(const Lobby&) = delete;
};

#endif
