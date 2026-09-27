#include <iostream>

#include "client.h"

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cout << "Se esperan 2 argumentos: hostname y puerto \n";
        return 1;
    }
    try {
        Client client = Client(argv[1], argv[2]);
        client.run();
    } catch (const std::exception& _) {
        std::cout << "Error durante la creacion del cliente o comunicación con el servidor \n";
        return 1;
    }
    return 0;
}
