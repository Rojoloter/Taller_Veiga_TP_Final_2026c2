#include "parser.h"

#include <sstream>
#include <string>
#include <vector>

Parser::Parser(ClientProtocol& protocol, ClientPrinter& printer):
        protocol(protocol), printer(printer) {}

PetType Parser::parse_pet(const std::string& pet_str) {
    if (pet_str == "cat")
        return PetType::CAT;
    if (pet_str == "dog")
        return PetType::DOG;
    return PetType::NONE;
}

std::string Parser::parse_game_name(std::istringstream& iss) {
    std::string name;
    std::getline(iss >> std::ws, name);
    return name;
}

void Parser::execute_command(const std::string& line) const {
    std::istringstream lector = std::istringstream(line);
    std::string command;
    lector >> command;
    if (command == "listar") {
        protocol.send_list();
        std::vector<GameInfo> info = protocol.receive_list();
        printer.print_list(info);
    } else if (command == "crear") {
        std::string pet;
        unsigned int max_players;
        lector >> pet >> max_players;
        std::string name = parse_game_name(lector);
        protocol.send_create(parse_pet(pet), static_cast<uint8_t>(max_players), name);
        printer.print_creation(protocol.receive_response());
    } else if (command == "unirse") {
        std::string pet;
        lector >> pet;
        std::string name = parse_game_name(lector);
        protocol.send_join(parse_pet(pet), name);
        printer.print_join(protocol.receive_response());
    }
}
