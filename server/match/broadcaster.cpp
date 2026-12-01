#include "server/match/broadcaster.h"

void Broadcaster::add(PlayerId id, Queue<ServerMessage>& queue) {
    std::lock_guard<std::mutex> lock(mutex);
    queues[id] = &queue;
}

void Broadcaster::remove(PlayerId id) {
    std::lock_guard<std::mutex> lock(mutex);
    queues.erase(id);
}

size_t Broadcaster::size() {
    std::lock_guard<std::mutex> lock(mutex);
    return queues.size();
}

void Broadcaster::send_to(PlayerId id, const ServerMessage& msg) {
    std::lock_guard<std::mutex> lock(mutex);
    const auto it = queues.find(id);
    if (it == queues.end()) {
        return;
    }
    try {
        // TODO: si try_push devuelve false (cola llena), el cliente está muy
        // atrasado. Por ahora se descarta el evento.
        it->second->try_push(msg);
    } catch (const ClosedQueue&) {
        queues.erase(it);  // Su Sender ya terminó.
    }
}

void Broadcaster::broadcast(const std::vector<ServerMessage>& msgs) {
    if (msgs.empty()) {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex);
    for (auto it = queues.begin(); it != queues.end();) {
        try {
            for (const ServerMessage& msg: msgs) {
                it->second->try_push(msg);
            }
            ++it;
        } catch (const ClosedQueue&) {
            it = queues.erase(it);  // erase devuelve el siguiente válido
        }
    }
}
