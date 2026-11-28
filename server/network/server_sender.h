#ifndef SERVER_SENDER_H
#define SERVER_SENDER_H

#include "common/messages/events.h"
#include "common/threads/queue.h"
#include "common/threads/thread.h"

#include "server/network/server_protocol.h"

// Hilo que saca eventos de la cola del cliente y se los envía por el socket.
// No es dueño de la cola ni del protocolo: los dos tienen que vivir más que
// el hilo.
// Termina cuando se cierra la cola (stop() o el ServerReceiver al irse el
// cliente) o cuando falla el envío. Al terminar cierra la cola, así el Match
// se entera por ClosedQueue de que ya nadie la lee.
class ServerSender: public Thread {
    Queue<ServerMessage>& queue;
    ServerProtocol& protocol;

    // Cierra la cola tolerando que ya esté cerrada.
    void close_queue();

public:
    ServerSender(Queue<ServerMessage>& queue, ServerProtocol& protocol);

    void run() override;

    // Cierra la cola para despertar el pop() bloqueado.
    void stop() override;

    ServerSender(const ServerSender&) = delete;
    ServerSender& operator=(const ServerSender&) = delete;
};

#endif
