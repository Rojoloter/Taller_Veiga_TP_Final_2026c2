#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include <stdexcept>

#include "../common/protocol.h"
#include "../common/byte_io.h"
class ClientProtocol: public Protocol{
    using Protocol::Protocol;
    public:
    ServerMessage recive_event_from_server();
    void send_command_to_server(const ClientMessage& message);
};

#endif
