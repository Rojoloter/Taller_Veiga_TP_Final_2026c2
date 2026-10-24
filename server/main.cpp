#include <cstdint>
#include <exception>
#include <iostream>
#include <string>

#include "acceptor.h"
#include "game_manager.h"

// TODO: por ahora todo hardcodeado, después se pasa por archivo
constexpr uint8_t MAX_PLAYERS = 4;

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Uso: " << argv[0] << " <puerto>" << std::endl;
        return 1;
    }

    try {
        GameManager manager;
        //TODO: Reemplazar por nombres creados por el cliente
        manager.create_game("granja-a", MAX_PLAYERS);
        manager.create_game("granja-b", MAX_PLAYERS);

        Acceptor acceptor(argv[1], manager);
        acceptor.start();

        // Espera la 'q' por entrada estándar para cerrar.
        std::string input;
        while (std::getline(std::cin, input) && input != "q") {}

        acceptor.stop();  // deja de aceptar y frena a todos los clientes
        acceptor.join();
        manager.stop_all();  // recién ahora, sin clientes, se frenan las partidas
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
