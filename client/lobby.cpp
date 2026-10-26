#include "lobby.h"

#include <variant>

Lobby::Lobby(ClientProtocol& protocol): protocol(protocol) {}

ResultadoLobby Lobby::crear_partida(const std::string& nombre_partida,
                                    const std::string& nombre_personaje) {
    protocol.send_lobby_command(CreateCommand{nombre_partida, nombre_personaje});
    return esperar_respuesta();
}

ResultadoLobby Lobby::unirse(const std::string& codigo, const std::string& nombre_personaje) {
    protocol.send_lobby_command(JoinCommand{codigo, nombre_personaje});
    return esperar_respuesta();
}

ResultadoLobby Lobby::esperar_respuesta() {
    const LobbyResponse respuesta = protocol.receive_lobby_response();

    if (const JoinedEvent* unido = std::get_if<JoinedEvent>(&respuesta)) {
        return ResultadoLobby{true, unido->id, unido->inv_code, ""};
    }
    const LobbyErrorEvent& error = std::get<LobbyErrorEvent>(respuesta);
    return ResultadoLobby{false, 0, "", error.reason};
}
