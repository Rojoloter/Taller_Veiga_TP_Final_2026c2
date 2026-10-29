#include "lobby.h"

#include <variant>

Lobby::Lobby(ClientProtocol& protocol): protocol(protocol) {}

LobbyResult Lobby::create_game(const std::string& nombre_partida,
                               const std::string& nombre_personaje) {
    protocol.send_lobby_command(CreateCommand{nombre_partida, nombre_personaje});
    return wait_response();
}

LobbyResult Lobby::join_game(const std::string& codigo, const std::string& nombre_personaje) {
    protocol.send_lobby_command(JoinCommand{codigo, nombre_personaje});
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
