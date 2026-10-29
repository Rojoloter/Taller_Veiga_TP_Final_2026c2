#include <QApplication>
#include <exception>
#include <iostream>

#include "client_protocol.h"
#include "game_loop.h"
#include "lobby.h"
#include "lobby_window.h"

int main(int argc, char* argv[]) try {
    if (argc != 3) {
        std::cerr << "Uso: " << argv[0] << " <host> <puerto>" << std::endl;
        return 1;
    }
    ClientProtocol protocol(Socket(argv[1], argv[2]));

    // Fase lobby: sincrónica, sin hilos.
    Lobby lobby(protocol);
    LobbyResult resultado{false, 0, "", ""};
    {
        QApplication app(argc, argv);
        if (run_lobby(lobby, resultado) != LobbyOutcome::JOINED) {
            return 0;
        }
    }

    // Fase partida: ahora se levantan ClientSender y ClientReceiver.
    GameLoop game_loop(protocol, resultado);
    game_loop.run();
    return 0;

} catch (const std::exception& e) {
    std::cerr << e.what() << std::endl;
    return 1;
}
