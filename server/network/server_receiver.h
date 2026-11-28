#ifndef SERVER_RECEIVER_H
#define SERVER_RECEIVER_H

#include <optional>

#include "common/messages/events.h"
#include "common/messages/lobby.h"
#include "common/network/protocol.h"
#include "common/threads/queue.h"
#include "common/threads/thread.h"

#include "server/match/game_manager.h"
#include "server/network/server_protocol.h"
#include "server/network/server_sender.h"

// Hilo que atiende lo que manda un cliente. Tiene dos fases:
//   1. Lobby: se une a una partida.
//   2. Juego: recibe comandos y los empuja a la cola de la partida.
// Al terminar se da de baja de la partida y cierra la cola de eventos,
// lo que hace terminar al Sender.
class ServerReceiver: public Thread {
    ServerProtocol& protocol;
    GameManager& manager;
    Queue<ServerMessage>& event_queue;
    ServerSender& sender;

    // Fase lobby: atiende consultas, CREATE y JOIN hasta que el cliente entra a una
    // partida. Devuelve nullopt si se va antes. Las respuestas las escribe
    // este hilo: el sender todavía no está corriendo, así que hay un solo
    // escritor en el socket.
    std::optional<JoinResult> lobby();

    // Crea la partida o se une, según el comando. Lanza ServerError si no se pudo.
    JoinResult execute(const LobbyCommand& command);

    // Loop principal que recibe comandos del cliente y los encola en la partida.
    void receive_commands(const JoinResult& join_result);

    // Cierra event_queue tolerando que ya esté cerrada.
    void close_event_queue();

public:
    ServerReceiver(ServerProtocol& protocol, GameManager& manager,
                   Queue<ServerMessage>& event_queue, ServerSender& sender);

    void run() override;

    // Deshabilito copia
    ServerReceiver(const ServerReceiver&) = delete;
    ServerReceiver& operator=(const ServerReceiver&) = delete;
};

#endif
