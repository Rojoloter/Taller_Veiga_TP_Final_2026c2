#include "server/handlers/chat_handler.h"

#include <algorithm>
#include <sstream>
#include <utility>

#include "common/messages/player_events.h"

namespace {

constexpr size_t MAX_CHAT_LENGTH = 200;

ChatMessageEvent system_message(std::string text) {
    return ChatMessageEvent{ChatKind::SYSTEM, "", std::move(text)};
}

bool is_blank(const std::string& text) {
    return text.find_first_not_of(" \t") == std::string::npos;
}

}  // namespace

ChatHandler::ChatHandler(Market& market, CheatHandler& cheats, CommunityCenterHandler& centro):
        market(market), cheats(cheats), centro(centro) {}

void ChatHandler::add_player(PlayerId id, const std::string& name) {
    names[id] = name.empty() ? "Jugador " + std::to_string(id) : name;
}

void ChatHandler::remove_player(PlayerId id) { names.erase(id); }

std::vector<TargetedEvent> ChatHandler::handle(PlayerId id, std::string text) {
    const auto sender = names.find(id);
    if (sender == names.end() || is_blank(text)) {
        return {};
    }
    if (text.size() > MAX_CHAT_LENGTH) {
        text.resize(MAX_CHAT_LENGTH);
    }
    if (text[0] == '@') {
        return private_message(id, text);
    }
    if (text[0] == '/') {
        // "/comando resto": separa el comando de sus argumentos.
        std::istringstream input(text.substr(1));
        std::string command;
        input >> command;
        std::string args;
        std::getline(input >> std::ws, args);
        if (Market::is_market_command(command)) {
            return market.handle(id, command, args);
        }
        if (CommunityCenterHandler::is_center_command(command)) {
            return centro.donate(id, args);
        }
        if (command == "cheat") {
            // Un cheat puede completar sets del centro comunitario: se anuncian
            // y se reparten sus premios como si se hubieran completado jugando.
            std::vector<TargetedEvent> eventos = cheats.handle(id, args);
            const std::vector<TargetedEvent> completados = centro.announce_new_completions();
            eventos.insert(eventos.end(), completados.begin(), completados.end());
            return eventos;
        }
        return {to_player(id, system_message("Comando desconocido: /" + command))};
    }
    return {to_all(ChatMessageEvent{ChatKind::PUBLIC, sender->second, text})};
}

std::vector<TargetedEvent> ChatHandler::private_message(PlayerId id, const std::string& text) {
    std::istringstream input(text.substr(1));
    std::string recipient_name;
    input >> recipient_name;
    std::string body;
    std::getline(input >> std::ws, body);
    if (recipient_name.empty() || body.empty()) {
        return {to_player(id, system_message("Para un mensaje privado: @jugador mensaje"))};
    }
    const auto recipient = std::find_if(names.begin(), names.end(), [&](const auto& entry) {
        return entry.second == recipient_name;
    });
    if (recipient == names.end()) {
        return {to_player(id, system_message(recipient_name + " no está conectado"))};
    }
    const ChatMessageEvent message{ChatKind::PRIVATE, names.at(id), text};
    if (recipient->first == id) {
        return {to_player(id, message)};  // a sí mismo: una sola vez
    }
    return {to_player(recipient->first, message), to_player(id, message)};
}
