#include "server_protocol.h"

#include <netinet/in.h>

#include "server_error.h"

std::string ServerProtocol::receive_game_name() {
    uint16_t name_len = 0;
    socket.recvall(&name_len, GAME_LETTERS_LEN);
    name_len = ntohs(name_len);
    std::vector<char> buffer(name_len);
    socket.recvall(buffer.data(), name_len);
    return std::string(buffer.data(), name_len);
}

Command ServerProtocol::build_command(uint8_t op) {
    Command cmd{};
    cmd.operation = static_cast<Operation>(op);
    switch (cmd.operation) {
        case Operation::CREATE: {
            uint8_t pet_byte = 0;
            uint8_t max_players = 0;
            socket.recvall(&pet_byte, PET_LEN);
            socket.recvall(&max_players, MAX_LEN);
            cmd.pet = static_cast<PetType>(pet_byte);
            cmd.max_players = max_players;
            cmd.game_name = receive_game_name();
            break;
        }
        case Operation::JOIN: {
            uint8_t pet_byte = 0;
            socket.recvall(&pet_byte, PET_LEN);
            cmd.pet = static_cast<PetType>(pet_byte);
            cmd.game_name = receive_game_name();
            break;
        }
        case Operation::LIST: {
            break;
        }
    }
    return cmd;
}

Command ServerProtocol::receive_command_from_client() {
    uint8_t op;
    int s = socket.recvall(&op, OP_LEN);
    if (s == 0) {
        throw ClientDisconnectError();
    }
    return build_command(op);
}

void ServerProtocol::send_response_to_client(const uint8_t status_code) {
    socket.sendall(&status_code, STATUS_LEN);
}

void ServerProtocol::send_list(const std::vector<Game>& games) {
    const uint16_t games_count = htons(static_cast<uint16_t>(games.size()));
    socket.sendall(&games_count, GAME_COUNT_LEN);
    for (const Game& game : games) {
        uint8_t current_players = game.get_current_players();
        uint8_t max_players = game.get_max_players();
        std::string game_name = game.get_name();
        uint16_t name_size = htons(static_cast<uint16_t>(game_name.size()));
        socket.sendall(&current_players, CURRENT_LEN);
        socket.sendall(&max_players, MAX_LEN);
        socket.sendall(&name_size, GAME_LETTERS_LEN);
        socket.sendall(game_name.data(), game_name.size());
    }
}

void ServerProtocol::stop() {
    socket.shutdown(2);
    socket.close();
}
