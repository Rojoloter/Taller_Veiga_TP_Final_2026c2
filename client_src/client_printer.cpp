#include "client_printer.h"

#include <iostream>

ClientPrinter::ClientPrinter() {  }

void ClientPrinter::print_creation(uint8_t status) {
    if (status == 0) {
        std::cout << "Creacion exitosa\n";
    } else {
        std::cout << "Creacion fallida\n";
    }
}

void ClientPrinter::print_join(uint8_t status) {
    if (status == 0) {
        std::cout << "Union exitosa\n";
    } else {
        std::cout << "Union fallida\n";
    }
}

void ClientPrinter::print_list(const std::vector<GameInfo>& games) {
    for (const GameInfo& game : games) {
        std::cout << game.name << " "
                  << static_cast<unsigned int>(game.current_players) << "/"
                  << static_cast<unsigned int>(game.max_players) << "\n";
    }
}
