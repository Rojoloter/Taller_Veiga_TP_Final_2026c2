#ifndef CLIENT_PRINTER_H
#define CLIENT_PRINTER_H
#include <cstdint>
#include <vector>

#include "client_protocol.h"


class ClientPrinter {
public:
    ClientPrinter();

    static void print_creation(uint8_t status);

    static void print_join(uint8_t status);

    static void print_list(const std::vector<GameInfo>& games);

    // Deshabilito copia
    ClientPrinter(const ClientPrinter&) = delete;
    ClientPrinter& operator=(const ClientPrinter&) = delete;
};


#endif
