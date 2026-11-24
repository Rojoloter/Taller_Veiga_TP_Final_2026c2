#include "lobby.h"

#include <variant>

Lobby::Lobby(ClientProtocol& protocol): protocol(protocol) {}

LobbyResult Lobby::create_game(const std::string& nombre_partida, const Character& personaje) {
    protocol.send_lobby_command(
            // TODO (cliente): elegir el mapa de los que llegan en MAPS; vacío = el por defecto.
            CreateCommand{nombre_partida, personaje.nombre, hairstyle_to_id(personaje.peinado), ""});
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
    const LobbyErrorEvent& error = std::get<LobbyErrorEvent>(respuesta);
    return LobbyResult{false, 0, "", error.reason};
}
