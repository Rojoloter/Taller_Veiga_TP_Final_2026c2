#include <iostream>

#include "../common_src/liberror.h"

#include "server.h"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cout << "Se espera 1 argumento: Puerto\n";
        return 1;
    }
    const char* port = argv[1];
    try {
        Server server = Server(port);
        server.start();
        std::string input;
        while (std::cin >> input) {
            if (input == "q") {
                break;
            }
        }
        server.stop();
        server.join();
        return 0;
    } catch (const LibError&) {
        std::cout << "Error creando socket\n";
        return 1;
    }
}
