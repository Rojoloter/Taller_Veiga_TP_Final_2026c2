#include <exception>
#include <iostream>

#include "client.h"

int main(int argc, char* argv[]) {
    try {
        Client client(argc, argv);
        return client.run();
    } catch (const std::exception& e) {
        std::cerr << "Error inesperado: " << e.what() << std::endl;
        return 1;
    }
}
