#include "client_protocol.h"

#include <netinet/in.h>

#include "../server_src/game.h"

void ClientProtocol::send_list() {
    const uint8_t op = static_cast<uint8_t>(Operation::LIST);
    socket.sendall(&op, OP_LEN);
}

void ClientProtocol::send_create(PetType pet, uint8_t max_players, const std::string& game_name) {
    const uint8_t op = static_cast<uint8_t>(Operation::CREATE);
    const uint8_t client_pet = static_cast<uint8_t>(pet);
    const uint16_t name_size = htons(static_cast<uint16_t>(game_name.size()));
    socket.sendall(&op, OP_LEN);
    socket.sendall(&client_pet, PET_LEN);
    socket.sendall(&max_players, MAX_LEN);
    socket.sendall(&name_size, GAME_LETTERS_LEN);
    socket.sendall(game_name.data(), game_name.size());
}

void ClientProtocol::send_join(PetType pet, const std::string& game_name) {
    const uint8_t op = static_cast<uint8_t>(Operation::JOIN);
    const uint8_t client_pet = static_cast<uint8_t>(pet);
    const uint16_t name_size = htons(static_cast<uint16_t>(game_name.size()));
    socket.sendall(&op, OP_LEN);
    socket.sendall(&client_pet, PET_LEN);
    socket.sendall(&name_size, GAME_LETTERS_LEN);
    socket.sendall(game_name.data(), game_name.size());
}

std::vector<GameInfo> ClientProtocol::receive_list() {
    uint16_t count = 0;
    socket.recvall(&count, GAME_COUNT_LEN);
    count = ntohs(count);
    std::vector<GameInfo> games;
    for (uint16_t i = 0; i < count; i++) {
        GameInfo info;
        socket.recvall(&info.current_players, CURRENT_LEN);
        socket.recvall(&info.max_players, MAX_LEN);
        uint16_t name_len = 0;
        socket.recvall(&name_len, GAME_LETTERS_LEN);
        name_len = ntohs(name_len);
        std::vector<char> buffer(name_len);
        socket.recvall(buffer.data(), name_len);
        info.name = std::string(buffer.data(), name_len);
        games.push_back(info);
    }
    return games;
}

uint8_t ClientProtocol::receive_response() {
    uint8_t status = 0;
    socket.recvall(&status, STATUS_LEN);
    return status;
}
