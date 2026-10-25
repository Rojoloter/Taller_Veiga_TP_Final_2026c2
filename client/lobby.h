#ifndef LOBBY_H
#define LOBBY_H

#include <string>

#include "../common/message.h"

#include "client_protocol.h"

// Resultado de intentar entrar a una partida.
struct ResultadoLobby {
    bool ok;
    PlayerId mi_id;      // Válido si ok.
    std::string codigo;  // Código de invitación, para mostrarlo y compartirlo. Válido si ok.
    std::string error;   // Motivo que mandó el server, si !ok.
};

// Fase de lobby del cliente: crear o unirse a una partida.
// Es sincrónica: cada método manda el comando y se queda esperando la
// respuesta del server, sin hilos. Recién cuando el cliente entró a una
// partida se crea la Conexion, que levanta ClientSender y ClientReceiver.
// Así nunca hay dos hilos usando el socket durante el lobby.
class Lobby {
    ClientProtocol& protocol;

    // Espera la respuesta del server y la traduce a ResultadoLobby.
    ResultadoLobby esperar_respuesta();

public:
    explicit Lobby(ClientProtocol& protocol);

    // Crea una partida nueva. Si sale bien, el server ya nos unió a ella.
    // Lanza ConnectionClosed si se pierde la conexión con el server.
    ResultadoLobby crear_partida(const std::string& nombre_partida,
                                 const std::string& nombre_personaje);

    // Se une a una partida existente con su código de invitación.
    // Lanza ConnectionClosed si se pierde la conexión con el server.
    ResultadoLobby unirse(const std::string& codigo, const std::string& nombre_personaje);

    Lobby(const Lobby&) = delete;
    Lobby& operator=(const Lobby&) = delete;
};

#endif
