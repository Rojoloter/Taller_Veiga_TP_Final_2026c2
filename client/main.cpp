#include <chrono>
#include <iostream>
#include <thread>
 #include <exception>
 
#include "conexion.h"
#include "imagen.h"
#include "parser.h"
#include "partida.h"
 
int main(int argc, char* argv[]) try {
    if (argc != 3) {
        return 1;
    }
    Conexion conexion(argv[1], argv[2]);
    conexion.send(JoinCommand{});
 
    Imagen imagen;
    Parser parser;
    Partida partida;
 
    bool running = true;
    auto next_frame = std::chrono::steady_clock::now();
 
    while (running && conexion.is_connected()) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (parser.es_salida(event))
                running = false;
            else if (auto cmd = parser.traducir(event))
                conexion.send(*cmd); 
        }
        while (auto msg = conexion.try_pop_event())
            partida.actualizar(*msg);
        imagen.render(partida);
        next_frame += std::chrono::milliseconds(16);
        if (next_frame < std::chrono::steady_clock::now())
            next_frame = std::chrono::steady_clock::now();
        std::this_thread::sleep_until(next_frame);
    }
 
    if (!conexion.is_connected())
        std::cout << "El servidor cerro la conexion.\n";
    return 0;
 
} catch (const std::exception& e) {
    std::cerr << e.what() << std::endl;
    return 1;
}
