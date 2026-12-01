#ifndef LOBBY_H
#define LOBBY_H

#include <stdexcept>
#include <string>
#include <vector>

#include "../../common/messages/lobby.h"
#include "../../common/messages/types.h"
#include "../character/character.h"
#include "../network/client_protocol.h"

// El server respondió una consulta del lobby con un error (por ejemplo, no pudo
// leer las partidas guardadas). La conexión sigue andando.
class LobbyRefused: public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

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

    // Los mapas con los que se puede crear una partida (los del editor que el
    // server tiene y son válidos), ordenados. Puede venir vacía.
    // Lanza ConnectionClosed si se pierde la conexión con el server.
    std::vector<std::string> list_maps();

    // De las partidas que tengo anotadas (LocalGames), las que siguen existiendo
    // en el server, con lo que se muestra de cada una. Para retomar una se usa
    // join_game con su código y el personaje con su nombre y peinado.
    // Lanza LobbyRefused si el server no las pudo listar, y ConnectionClosed si
    // se pierde la conexión con el server.
    std::vector<SavedGameInfo> list_saved_games(const std::vector<SavedGameQuery>& anotadas);

    // Crea una partida nueva en el mapa `mapa` (uno de list_maps; vacío, el
    // del server por defecto). Si sale bien, el server ya nos unió a ella.
    // Lanza ConnectionClosed si se pierde la conexión con el server.
    LobbyResult create_game(const std::string& nombre_partida, const Character& personaje,
                            const std::string& mapa = "");

    // Se une a una partida existente con su código de invitación.
    // Lanza ConnectionClosed si se pierde la conexión con el server.
    LobbyResult join_game(const std::string& codigo, const Character& personaje);

    Lobby(const Lobby&) = delete;
    Lobby& operator=(const Lobby&) = delete;
};

#endif
