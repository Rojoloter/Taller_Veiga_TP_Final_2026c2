#ifndef BROADCASTER_H
#define BROADCASTER_H

#include <map>
#include <mutex>
#include <vector>

#include "../common/messages/events.h"
#include "../common/messages/types.h"
#include "../common/threads/queue.h"

// Guarda las colas de eventos de los jugadores de una partida y les reparte los mensajes.
// Es lo único de la partida que tocan varios hilos: los receivers (add/remove) y el
// hilo Match (send_to/broadcast). Por eso el mutex está acá.
class Broadcaster {
    std::mutex mutex;
    std::map<PlayerId, Queue<ServerMessage>*> queues;

public:
    Broadcaster() = default;

    // La cola le pertenece al ClientHandler: hay que llamar a remove antes de cerrarla o
    // destruirla.
    void add(PlayerId id, Queue<ServerMessage>& queue);
    void remove(PlayerId id);

    size_t size();

    // Mensaje para un solo jugador
    void send_to(PlayerId id, const ServerMessage& msg);

    // Manda los mensajes a todos los jugadores. El hilo Match lo llama
    // una vez por tick con los eventos acumulados.
    void broadcast(const std::vector<ServerMessage>& msgs);

    Broadcaster(const Broadcaster&) = delete;
    Broadcaster& operator=(const Broadcaster&) = delete;
};

#endif
