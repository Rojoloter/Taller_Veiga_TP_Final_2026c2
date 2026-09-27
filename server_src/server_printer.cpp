#include "server_printer.h"
#include "iostream"
#include <string>

#define MAX_QUEUE_SIZE 100

ServerPrinter::ServerPrinter() : queue(MAX_QUEUE_SIZE){  }

void ServerPrinter::print(const std::string& msg) {
    queue.push(msg);
}

void ServerPrinter::run() {
    try {
        while (should_keep_running()) {
            std::string msg = queue.pop();
            std::cout << msg << "\n";
        }
    } catch (const ClosedQueue&) {
        // Se cerró la cola porque se llamó a Printer::stop()
    }
}

void ServerPrinter::stop() {
    Thread::stop();
    queue.close();
}
