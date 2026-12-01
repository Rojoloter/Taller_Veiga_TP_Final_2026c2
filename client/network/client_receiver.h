#ifndef CLIENT_RECEIVER_H
#define CLIENT_RECEIVER_H

#include "../../common/messages/events.h"
#include "../../common/threads/queue.h"
#include "../../common/threads/thread.h"

#include "client_protocol.h"

// Hilo que recibe eventos del servidor y los pone en la cola de entrada,
// de donde los saca el loop de la interfaz.
// No es dueño de la cola ni del protocolo: los dos tienen que vivir más que
// el hilo.
// Termina cuando el servidor cierra la conexión o cuando se hace
// protocol.stop() (shutdown del socket). Al terminar cierra la cola, así la
// interfaz se entera por ClosedQueue de que se perdió la conexión.
class ClientReceiver: public Thread {
    Queue<ServerMessage>& queue;
    ClientProtocol& protocol;

    // Cierra la cola tolerando que ya esté cerrada.
    void close_queue();

public:
    ClientReceiver(Queue<ServerMessage>& queue, ClientProtocol& protocol);

    void run() override;

    ClientReceiver(const ClientReceiver&) = delete;
    ClientReceiver& operator=(const ClientReceiver&) = delete;
};

#endif
