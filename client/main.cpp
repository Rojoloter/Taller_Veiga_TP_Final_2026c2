#include <QApplication>
#include <chrono>
#include <exception>
#include <iostream>
#include <thread>

#include "client_protocol.h"
#include "conexion.h"
#include "imagen.h"
#include "lobby.h"
#include "parser.h"
#include "partida.h"
#include "ventana_lobby.h"


// TODO: modularizar main
int main(int argc, char* argv[]) try {
    if (argc != 3) {
        std::cerr << "Uso: " << argv[0] << " <host> <puerto>" << std::endl;
        return 1;
    }
    ClientProtocol protocol(Socket(argv[1], argv[2]));

    // Fase lobby: sincrónica, sin hilos.
    Lobby lobby(protocol);

    QApplication app(argc, argv);
    const ResultadoLobby resultado = mostrar_ventana_lobby(lobby);
    if (!resultado.ok) {
        return 0;
    }
    std::cout << "Entraste a la partida. Código de invitación: " << resultado.codigo << std::endl;

    // Fase partida: ahora se levantan ClientSender y ClientReceiver.
    Conexion conexion(protocol);

    Imagen imagen;
    Parser parser;
    Partida partida(resultado.mi_id);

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
        while (auto msg = conexion.try_pop_event()) partida.actualizar(*msg);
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
