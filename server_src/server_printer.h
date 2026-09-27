#ifndef PRINTER_H
#define PRINTER_H
#include <string>

#include "queue.h"
#include "thread.h"


class ServerPrinter: public Thread {
    Queue<std::string> queue;

public:
    ServerPrinter();

    // Agrega strings a la cola para imprimir
    void print(const std::string& msg);

    // Imprime el ultimo mensaje en la cola
    void run() override;

    // Ademas de cambiar el bool keep_running del thread a false, cierra la cola (juajua)
    void stop() override;

    // Deshabilito copia
    ServerPrinter(const ServerPrinter&) = delete;
    ServerPrinter& operator=(const ServerPrinter&) = delete;
};


#endif
