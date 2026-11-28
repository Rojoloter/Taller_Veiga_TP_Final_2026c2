#include "lobby.h"

#include <stdexcept>
#include <variant>

Lobby::Lobby(ClientProtocol& protocol): protocol(protocol) {}

std::vector<std::string> Lobby::list_maps() {
    protocol.send_lobby_command(ListMapsCommand{});
    const LobbyResponse respuesta = protocol.receive_lobby_response();
    const MapsEvent* mapas = std::get_if<MapsEvent>(&respuesta);
    if (!mapas) {
        throw std::runtime_error("el server no respondió la lista de mapas");
    }
    return mapas->names;
}

std::vector<SavedGameInfo> Lobby::list_saved_games(const std::vector<SavedGameQuery>& anotadas) {
    protocol.send_lobby_command(ListSavedGamesCommand{anotadas});
    const LobbyResponse respuesta = protocol.receive_lobby_response();
    if (const SavedGamesEvent* partidas = std::get_if<SavedGamesEvent>(&respuesta)) {
        return partidas->games;
    }
    // Listarlas puede fallar en el server (no puede leer la carpeta): llega su error.
    if (const LobbyErrorEvent* error = std::get_if<LobbyErrorEvent>(&respuesta)) {
        throw LobbyRefused(error->reason);
    }
    throw std::runtime_error("el server no respondió la lista de partidas");
}

LobbyResult Lobby::create_game(const std::string& nombre_partida, const Character& personaje,
                               const std::string& mapa) {
    protocol.send_lobby_command(CreateCommand{nombre_partida, personaje.nombre,
                                              hairstyle_to_id(personaje.peinado), mapa});
    return wait_response();
}

LobbyResult Lobby::join_game(const std::string& codigo, const Character& personaje) {
    protocol.send_lobby_command(
            JoinCommand{codigo, personaje.nombre, hairstyle_to_id(personaje.peinado)});
    return wait_response();
}

LobbyResult Lobby::wait_response() {
    const LobbyResponse respuesta = protocol.receive_lobby_response();

    if (const JoinedEvent* unido = std::get_if<JoinedEvent>(&respuesta)) {
        return LobbyResult{true, unido->id, unido->inv_code, ""};
    }
    const LobbyErrorEvent* error = std::get_if<LobbyErrorEvent>(&respuesta);
    if (!error) {
        throw std::runtime_error("respuesta inesperada del server");  // un MapsEvent suelto
    }
    return LobbyResult{false, 0, "", error->reason};
}
