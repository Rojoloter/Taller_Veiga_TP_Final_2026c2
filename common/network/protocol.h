#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "../messages/types.h"

#include "socket.h"

// Base de ClientProtocol y ServerProtocol: es dueña del socket de una conexión.
class Protocol {
protected:
    Socket socket;

public:
    explicit Protocol(Socket skt);

    // Indica si algún extremo (envío o recepción) del socket está cerrado.
    bool is_closed() const;

    // Corta la conexión (shutdown) y desbloquea a quien esté en recv/send.
    // No libera el fd: eso lo hace el destructor. Se puede llamar más de
    // una vez y desde otro hilo.
    void stop();

    Protocol(const Protocol&) = delete;
    Protocol& operator=(const Protocol&) = delete;

    virtual ~Protocol() = default;
};

#endif
