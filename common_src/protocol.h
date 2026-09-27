#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <cstdint>

#include "socket.h"

#define OP_LEN 1
#define STATUS_LEN 1
#define PET_LEN 1
#define GAME_LETTERS_LEN 2
#define GAME_COUNT_LEN 2
#define CURRENT_LEN 1
#define MAX_LEN 1

enum class Operation : uint8_t {
    JOIN = 1,
    LIST = 2,
    CREATE = 3
};

enum class PetType : uint8_t {
    NONE = 0,
    CAT = 1,
    DOG = 2
};

class Protocol {
protected:
    Socket socket;

public:
    explicit Protocol(Socket skt);

    // Chequea si algún extremo del socket está cerrado
    bool is_closed() const;

    // Deshabilito copia
    Protocol(const Protocol&) = delete;
    Protocol& operator=(const Protocol&) = delete;
};


#endif
