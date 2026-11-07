#include "game_manager.h"

#include <algorithm>
#include <random>
#include <utility>

#include "server_error.h"

namespace {
constexpr int CODE_LENGTH = 6;
}

GameManager::GameManager(uint8_t max_players): max_players(max_players) {}

std::string GameManager::generate_code() {
    static const std::string alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    std::random_device rd;
    std::uniform_int_distribution<size_t> pick(0, alphabet.size() - 1);

    std::string code(CODE_LENGTH, ' ');
    std::generate(code.begin(), code.end(), [&]() { return alphabet[pick(rd)]; });
    return code;
}

JoinResult GameManager::create_game(const std::string& name, HairstyleId hairstyle,
                                   Queue<ServerMessage>& event_queue) {
    if (name.empty()) {
        throw InvalidNameLenError();
    }
    std::lock_guard<std::mutex> lock(mutex);

    std::string code;
    do {
        code = generate_code();
    } while (matches.count(code) > 0);

    auto match = std::make_unique<Match>(code, name, max_players);
    JoinResult result = match->add_player(event_queue, hairstyle);
    match->start();
    matches.emplace(std::move(code), std::move(match));
    return result;
}

JoinResult GameManager::join_game(const std::string& code, HairstyleId hairstyle,
                                  Queue<ServerMessage>& event_queue) {
    std::lock_guard<std::mutex> lock(mutex);
    auto it = matches.find(code);
    if (it == matches.end()) {
        throw GameNotFoundError();
    }
    return it->second->add_player(event_queue,hairstyle);
}

void GameManager::stop_all() {
    std::lock_guard<std::mutex> lock(mutex);
    for (auto& entry: matches) {
        entry.second->stop();
    }
    for (auto& entry: matches) {
        entry.second->join();
    }
    matches.clear();
}

GameManager::~GameManager() { stop_all(); }
