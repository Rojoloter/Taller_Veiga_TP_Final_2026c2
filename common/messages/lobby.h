#ifndef MESSAGES_LOBBY_H
#define MESSAGES_LOBBY_H

#include <string>
#include <variant>
#include <vector>

#include "types.h"

// Mensajes del lobby: antes de entrar a una partida (crearla, unirse,
// retomarla, pedir los mapas). El lobby es sincrónico: el cliente manda un
// comando y espera la respuesta.

// Lobby: unirse a una partida con su código de invitación.
struct JoinCommand {
    std::string inv_code;
    std::string player_name;
    HairstyleId hairstyle;
};

// Lobby: crear una partida. El código de invitación lo genera el server y
// llega en el JoinedEvent.
struct CreateCommand {
    std::string game_name;
    std::string player_name;
    HairstyleId hairstyle;
    std::string map_name;
};

// Lobby: pedir la lista de mapas (llega un MapsEvent).
struct ListMapsCommand {};

// Una partida en la que estuvo el cliente: la anota él (no hay cuentas), con el
// código de la partida y el nombre de su personaje.
struct SavedGameQuery {
    std::string inv_code;
    std::string player_name;
};

// Lobby: preguntar cuáles de las partidas que el cliente tiene anotadas siguen
// existiendo (guardadas o abiertas en el server). Llega un SavedGamesEvent solo
// con esas.
struct ListSavedGamesCommand {
    std::vector<SavedGameQuery> games;
};

/*
 * Lo que el cliente puede mandar durante el lobby. El lobby es sincrónico
 * (mandar y esperar la respuesta, sin Sender/Receiver), así que estos
 * mensajes no pasan por las colas y van en su propio variant.
 * */
using LobbyCommand =
        std::variant<CreateCommand, JoinCommand, ListMapsCommand, ListSavedGamesCommand>;

// Lobby: respuesta a un CreateCommand o JoinCommand exitoso.
struct JoinedEvent {
    PlayerId id;           // El id del jugador dentro de la partida.
    std::string inv_code;  // Código de invitación, para mostrarlo y compartirlo.
};

// Lobby: respuesta a un CreateCommand o JoinCommand que falló (código
// inexistente, partida llena...).
struct LobbyErrorEvent {
    std::string reason;
};

// Lobby: respuesta a un ListMapsCommand, con los nombres de los mapas válidos
// del server (los que se hicieron con el editor), ordenados.
struct MapsEvent {
    std::vector<std::string> names;
};

// Una entrada por personaje. Para retomarlo se usa JOIN con su código y nombre.
struct SavedGameInfo {
    std::string inv_code;
    std::string game_name;
    std::string player_name;
    HairstyleId hairstyle;  // Para mostrar la imagen del personaje.
    bool multiplayer;       // Si en la partida hay más de un personaje.
};

// Lobby: respuesta a un ListSavedGamesCommand, en el mismo orden en que se
// preguntaron. Las que no existen (o ya no tienen ese personaje) no vienen.
struct SavedGamesEvent {
    std::vector<SavedGameInfo> games;
};

/*
 * Lo que el server responde durante el lobby (ver LobbyCommand).
 * */
using LobbyResponse = std::variant<JoinedEvent, LobbyErrorEvent, MapsEvent, SavedGamesEvent>;

#endif
