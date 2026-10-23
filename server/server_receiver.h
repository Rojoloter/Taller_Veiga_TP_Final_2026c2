#ifndef SERVER_RECEIVER_H
#define SERVER_RECEIVER_H

#include "../common/protocol.h"
#include "../common/queue.h"
#include "../common/thread.h"

#include "game_manager.h"
#include "server_protocol.h"

// Hilo que atiende lo que manda un cliente. Tiene dos fases:
//   1. Lobby: se une a una partida (por ahora, siempre a "default").
//   2. Juego: recibe comandos y los empuja a la cola de la partida.
// Al terminar se da de baja de la partida y cierra la cola de eventos,
// lo que hace terminar al Sender.
class ServerReceiver: public Thread {
    ServerProtocol& protocol;
    GameManager& manager;
    Queue<ServerMessage>& event_queue;

    // Fase lobby: espera el JOIN del cliente. Devuelve false si se
    // desconectó antes o mandó otra cosa.
    // TODO: pasa a ser un loop que atiende listar / crear / unirse.
    bool wait_for_join(JoinCommand& command);

    // Loop principal que recibe comandos del cliente y los encola en la partida.
    void receive_commands(const JoinResult& join_result);

    // Cierra event_queue tolerando que ya esté cerrada.
    void close_event_queue();

public:
    ServerReceiver(ServerProtocol& protocol, GameManager& manager,
                   Queue<ServerMessage>& event_queue);

    void run() override;

    // Deshabilito copia
    ServerReceiver(const ServerReceiver&) = delete;
    ServerReceiver& operator=(const ServerReceiver&) = delete;
};

#endif
