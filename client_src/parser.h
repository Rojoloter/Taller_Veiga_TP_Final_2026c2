#ifndef PARSER_H
#define PARSER_H
#include <string>

#include "client_printer.h"
#include "client_protocol.h"


class Parser {
    ClientProtocol& protocol;
    ClientPrinter& printer;

    static PetType parse_pet(const std::string& pet_str);
    static std::string parse_game_name(std::istringstream& iss);

public:
    Parser(ClientProtocol& protocol, ClientPrinter& printer);

    // Ejecuta el comando pasado como input
    void execute_command(const std::string& line) const;

    // Deshabilito copia
    Parser(const Parser&) = delete;
    Parser& operator=(const Parser&) = delete;
};


#endif
