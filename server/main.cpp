#include <cstdint>
#include <exception>
#include <iostream>
#include <string>

#include "../common/resources_path.h"
#include "config/game_config.h"

#include "server/network/acceptor.h"
#include "server/match/game_manager.h"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Uso: " << argv[0] << " <puerto>" << std::endl;
        return 1;
    }

    try {
        // Los valores del juego: ~/.config/<juego>/server.toml, o el inicial del repo.
        const std::string ruta = config_file("server.toml");
        const GameConfig config = load_game_config(ruta);
        std::cout << "Configuración: " << ruta << std::endl;
        GameManager manager(config.max_players, config);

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
