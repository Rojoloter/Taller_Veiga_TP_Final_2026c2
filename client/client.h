#ifndef CLIENT_H
#define CLIENT_H

#include <memory>

#include "lobby/lobby.h"
#include "network/client_protocol.h"

// La aplicación cliente. Corre sus fases en orden:
//   1. Pantalla de conexión (Qt): el usuario elige el servidor y se conecta.
//   2. Lobby (Qt): crear o unirse a una partida. Si acá se cae la conexión,
//      vuelve a la pantalla de conexión.
//   3. Partida (SDL): el GameLoop, hasta que el jugador sale o el server cierra.
// Qt se destruye entero antes de arrancar la ventana de SDL, así nunca corren a
// la vez. El audio (también SDL) vive durante las tres fases.
class Client {
    int& argc;
    char** argv;

    // Fases 1 y 2. Devuelve el protocolo ya unido a una partida (y completa
    // `resultado`), o nullptr si el usuario cerró las ventanas.
    std::unique_ptr<ClientProtocol> enter_game(LobbyResult& resultado);

public:
    // QApplication guarda una referencia a argc: tiene que vivir más que el Client.
    Client(int& argc, char** argv);

    // Corre todo el cliente. Devuelve el código de salida del proceso.
    int run();

    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;
};

#endif
