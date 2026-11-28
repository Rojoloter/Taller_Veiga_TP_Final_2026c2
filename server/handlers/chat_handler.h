#ifndef CHAT_HANDLER_H
#define CHAT_HANDLER_H

#include <map>
#include <string>
#include <vector>

#include "common/messages/types.h"

#include "server/handlers/cheat_handler.h"
#include "server/handlers/community_center_handler.h"
#include "server/handlers/market.h"
#include "server/match/targeted_event.h"

/*
 * Atiende los mensajes del chat: los reparte entre los jugadores y ejecuta
 * los /comandos. Guarda el nombre de cada jugador, que solo se usa acá.
 * */
class ChatHandler {
    std::map<PlayerId, std::string> names;
    Market& market;
    CheatHandler& cheats;
    CommunityCenterHandler& centro;

    // "@jugador texto": solo al destinatario (y una copia al que lo mandó).
    std::vector<TargetedEvent> private_message(PlayerId id, const std::string& text);

public:
    ChatHandler(Market& market, CheatHandler& cheats, CommunityCenterHandler& centro);

    // Si el nombre llega vacío, usa "Jugador <id>".
    void add_player(PlayerId id, const std::string& name);
    void remove_player(PlayerId id);

    // Un mensaje del jugador. Devuelve los eventos para los jugadores;
    // vacío si no hay nada que mandar.
    std::vector<TargetedEvent> handle(PlayerId id, std::string text);

    ChatHandler(const ChatHandler&) = delete;
    ChatHandler& operator=(const ChatHandler&) = delete;
};

#endif
