#include "client.h"

#include <iostream>
#include "client_protocol.h"
#include "parser.h"
#include <utility>

Client::Client(const char* hostname, const char* port):
        socket(hostname, port) {}

void Client::run() {
    ClientProtocol protocol = ClientProtocol(std::move(socket));
    ClientPrinter printer = ClientPrinter();
    Parser parser = Parser(protocol, printer);
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == "fin") {
            break;
        }
        parser.execute_command(line);
    }
}
