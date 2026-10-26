#include "match.h"

#include <chrono>
#include <thread>
#include <variant>
#include <iostream>

#include "server_error.h"

Match::Match(const std::string& code, const std::string& name, uint8_t max_players):
        code(code), name(name), max_players(max_players), game(name, max_players) {}


void Match::run() {
    using clock = std::chrono::steady_clock;
    const auto tick = std::chrono::milliseconds(1000 / TICKS_PER_SECOND);
    auto next_tick = clock::now();

    while (should_keep_running()) {
        process_commands();

        next_tick += tick;
        const auto now = clock::now();
        if (next_tick < now) {
            // Nos atrasamos: se descartan los ticks perdidos en vez de
            // ejecutarlos todos seguidos para recuperar.
            next_tick = now;
        }
        std::this_thread::sleep_until(next_tick);
    }
}

void Match::process_commands() {
    PlayerCommand cmd;
    while (command_queue.try_pop(cmd)) {
        try {
            std::visit([this, &cmd](const auto& msg) { handle(cmd.id, msg); }, cmd.msg);
        } catch (const std::exception& e) {
            // Un comando inválido se descarta para que no se congele la partida
            std::cerr << "Comando descartado del jugador " << +cmd.id << ": "
                      << e.what() << std::endl;
        }
    }
}

void Match::handle(PlayerId id, const JoinCommand&) {
    // TODO: la posición inicial sale del mapa (la cama del jugador).
    const Position initial{0, 0};
    game.add_player(id, initial);

    // al nuevo jugador: su id y la posición de todos los jugadores ya presentes.
    send_to(id, YourIdEvent{id});
    for (const auto& [other_id, pos]: game.get_players_positions()) {
        if (other_id != id) {
            send_to(id, PlayerJoinedEvent{other_id, pos});
        }
    }

    // a todos los jugadores: el nuevo jugador y su posición inicial.
    broadcast(PlayerJoinedEvent{id, initial});
}

void Match::handle(PlayerId id, const MoveCommand& cmd) {
    game.move_player(id, cmd.dir);

    const auto positions = game.get_players_positions();
    const auto it = positions.find(id);
    if (it == positions.end()) {
        return;
    }
    // a todos los jugadores: la nueva posición del jugador que se movió.
    broadcast(PlayerMovedEvent{id, it->second});
}

void Match::handle(PlayerId id, const DisconnectCommand&) {
    game.remove_player(id);
    // a todos los jugadores: el jugador se fue de la partida.
    broadcast(PlayerLeftEvent{id});
}

void Match::send_to(PlayerId id, const ServerMessage& msg) {
    std::lock_guard<std::mutex> lock(mutex);
    const auto it = event_queues.find(id);
    if (it == event_queues.end()) {
        return;
    }
    try {
        // TODO: si try_push devuelve false (cola llena), el cliente está muy
        // atrasado. Por ahora se descarta el evento.
        it->second->try_push(msg);
    } catch (const ClosedQueue&) {
        event_queues.erase(it);  // Su Sender ya terminó.
    }
} 

// TODO: sacar el broadcast a otra clase
void Match::broadcast(const ServerMessage& msg) {
    std::lock_guard<std::mutex> lock(mutex);
    for (auto it = event_queues.begin(); it != event_queues.end();) {
        try {
            it->second->try_push(msg);
            ++it;
        } catch (const ClosedQueue&) {
            it = event_queues.erase(it);  // erase devuelve el siguiente válido
        }
    }
}

// Llamados desde el hilo de cada ClientHandler

JoinResult Match::add_player(Queue<ServerMessage>& event_queue) {
    std::lock_guard<std::mutex> lock(mutex);
    if (event_queues.size() >= max_players) {
        throw GameFullError();
    }
    const PlayerId id = next_id++;
    event_queues[id] = &event_queue;
    command_queue.push(PlayerCommand{id, JoinCommand{}});
    return {id, command_queue, *this};
}

void Match::remove_player(PlayerId id) {
    std::lock_guard<std::mutex> lock(mutex);
    event_queues.erase(id);
    command_queue.push(PlayerCommand{id, DisconnectCommand{}});
}

const std::string& Match::get_code() const {
    return code;
}
