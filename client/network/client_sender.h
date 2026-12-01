#ifndef CLIENT_SENDER_H
#define CLIENT_SENDER_H

#include "../../common/messages/commands.h"
#include "../../common/threads/queue.h"
#include "../../common/threads/thread.h"

#include "client_protocol.h"

// Hilo que saca comandos de la cola de salida y se los envía al servidor.
// No es dueño de la cola ni del protocolo: los dos tienen que vivir más que
// el hilo.
// Termina cuando se cierra la cola (stop()) o cuando falla el envío. Al
// terminar cierra la cola, así quien encola se entera por ClosedQueue.
class ClientSender: public Thread {
    Queue<ClientMessage>& queue;
    ClientProtocol& protocol;

    // Cierra la cola tolerando que ya esté cerrada.
    void close_queue();

public:
    ClientSender(Queue<ClientMessage>& queue, ClientProtocol& protocol);

    void run() override;

    // Cierra la cola para despertar el pop() bloqueado.
    void stop() override;

    ClientSender(const ClientSender&) = delete;
    ClientSender& operator=(const ClientSender&) = delete;
};

#endif
