#include "client.h"

#include <QApplication>

#include <SDL2/SDL.h>

#include "audio/audio_player.h"
#include "game/game_loop.h"
#include "lobby/lobby_style.h"
#include "lobby/windows/connection_window.h"
#include "lobby/windows/lobby_window.h"

Client::Client(int& argc, char** argv): argc(argc), argv(argv) {}

int Client::run() {
    {
        // El audio vive durante todo el cliente: la música del lobby sigue
        // sonando hasta que la partida pone la de su zona.
        AudioPlayer audio;
        audio.play_music(MusicTrack::LOBBY);

        LobbyResult resultado{false, 0, "", ""};
        std::unique_ptr<ClientProtocol> protocol = enter_game(resultado);
        if (protocol) {
            GameLoop game_loop(*protocol, resultado, audio);
            game_loop.run();
        }
    }
    // Cada parte de SDL apaga lo suyo; esto libera lo que quede.
    SDL_Quit();
    return 0;
}

std::unique_ptr<ClientProtocol> Client::enter_game(LobbyResult& resultado) {
    // Vive solo durante las fases 1 y 2: se destruye al volver de acá, antes
    // de que se cree la ventana de SDL.
    QApplication app(argc, argv);
    apply_lobby_style(app);

    while (true) {
        ConnectionWindow connection_window;
        if (connection_window.exec() != QDialog::Accepted) {
            return nullptr;
        }
        std::unique_ptr<ClientProtocol> protocol = connection_window.take_protocol();

        Lobby lobby(*protocol);
        switch (run_lobby(lobby, resultado)) {
            case LobbyOutcome::JOINED:
                return protocol;
            case LobbyOutcome::CANCELLED:
                return nullptr;
            case LobbyOutcome::CONNECTION_LOST:
                continue;  // Vuelve a la pantalla de conexión.
        }
    }
}
