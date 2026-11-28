#include "server/match/match.h"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <optional>
#include <thread>
#include <utility>
#include <variant>

#include "server/persistance/game_storage.h"
#include "server/server_error.h"

Match::Match(const std::string& code, const std::string& name, uint8_t max_players, Map map,
             const GameConfig& config):
        code(code),
        name(name),
        max_players(max_players),
        game(name, max_players, std::move(map), config),
        market(game),
        cheat_handler(game),
        action_handler(game, market),
        center_handler(game),
        chat_handler(market, cheat_handler, center_handler),
        gift_handler(game),
        chest_handler(game) {}


Match::Match(const MatchSaveData& data):
        code(data.code),
        name(data.game.game_name),
        max_players(data.game.config.max_players),
        game(data.game),
        market(game),
        cheat_handler(game),
        action_handler(game, market),
        center_handler(game),
        chat_handler(market, cheat_handler, center_handler),
        gift_handler(game),
        chest_handler(game),
        player_ids(data.player_ids),
        saved_hairstyles(data.hairstyles),
        multiplayer(data.multiplayer) {
    if (player_ids.size() != data.game.players.size()) {
        throw InvalidItemError();
    }

    for (const auto& pair: player_ids) {
        reserved_ids.insert(pair.second);
    }

    for (const auto& player: data.game.players) {
        if (reserved_ids.count(player.id) == 0) {
            throw InvalidItemError();
        }
    }
}

void Match::run() {
    using clock = std::chrono::steady_clock;
    const auto rate = std::chrono::nanoseconds(1'000'000'000 / TICKS_PER_SECOND);
    auto next_tick = clock::now();
    auto last_tick = next_tick;
    while (should_keep_running()) {
        const auto start = clock::now();
        const auto dt = std::chrono::duration_cast<std::chrono::milliseconds>(start - last_tick);
        last_tick = start;
        tick(dt.count());
        next_tick += rate;
        const auto now = clock::now();
        if (next_tick < now) {
            // Nos atrasamos: se saltean solo los ticks que se perdieron enteros,
            // y el siguiente se ejecuta enseguida para aprovechar el que quedó a medias.
            next_tick += ((now - next_tick) / rate) * rate;
        }
        std::this_thread::sleep_until(next_tick);  // si ya pasó, vuelve enseguida
    }
}

void Match::tick(int64_t dt_ms) {
    process_commands();
    const MineUpdate mine_update = game.tick_mine(dt_ms);
    pending.insert(pending.end(), mine_update.events.begin(), mine_update.events.end());
    for (const PlayerId id: mine_update.hurt_players) {
        broadcaster.send_to(id, game.get_status(id));
    }
    const auto eventos = game.tick(dt_ms);
    pending.insert(pending.end(), eventos.begin(), eventos.end());
    send_condition_changes();
    broadcaster.broadcast(pending);
    pending.clear();
}

void Match::process_commands() {
    PlayerCommand cmd;
    while (command_queue.try_pop(cmd)) {
        try {
            std::visit([this, &cmd](const auto& msg) { handle(cmd.id, msg); }, cmd.msg);
        } catch (const std::exception& e) {
            // Un comando inválido se descarta para que no se congele la partida
            std::cerr << "Comando descartado del jugador " << +cmd.id << ": " << e.what()
                      << std::endl;
        }
    }
}

PlayerId Match::take_free_id() {
    while (reserved_ids.count(next_id) > 0) {
        ++next_id;  // al pasar de 255 vuelve a 0: sigue buscando
    }
    const PlayerId id = next_id++;
    reserved_ids.insert(id);
    return id;
}

void Match::handle(PlayerId id, const JoinCommand& cmd) {
    // El Game lo ubica al lado de la cabaña.
    const Position initial = game.add_player(id);
    hairstyles[id] = cmd.hairstyle;
    conditions[id] = game.get_player_condition(id);
    chat_handler.add_player(id, cmd.player_name);
    gift_handler.add_player(id, cmd.player_name);

    // al nuevo jugador: primero la zona, para que la tenga antes de dibujar a los jugadores.
    broadcaster.send_to(id, ZoneEvent{game.get_player_zone(id)});
    // al nuevo jugador: los animales de la granja.
    broadcaster.send_to(id, game.get_animals());
    // al nuevo jugador: los muebles de la granja.
    broadcaster.send_to(id, game.get_furniture());
    // al nuevo jugador: la granja y el pueblo enteros, para el mapa general.
    broadcaster.send_to(id, WorldMapEvent{game.get_map().farm, game.get_map().town});
    // al nuevo jugador: la tierra de la granja que ya trabajaron los demás.
    send(action_handler.farm_soil_snapshot(id));
    // al nuevo jugador: la posición de todos los jugadores ya presentes.
    // (Su propio id ya lo conoce: le llegó en el JoinedEvent del lobby.)
    for (const auto& [other_id, pos]: game.get_players_positions()) {
        if (other_id != id) {
            broadcaster.send_to(id,
                                PlayerJoinedEvent{other_id, pos, game.get_player_zone_id(other_id),
                                                  hairstyles[other_id], conditions[other_id]});
        }
    }
    broadcaster.send_to(id, game.get_time());
    broadcaster.send_to(id, InventoryUpdatedEvent{game.get_inventory(id)});
    broadcaster.send_to(id, game.get_status(id));
    // al nuevo jugador: los premios de los sets del centro comunitario que ya estaban completos.
    send(center_handler.grant_pending(id));
    pending.push_back(PlayerJoinedEvent{id, initial, game.get_player_zone_id(id), cmd.hairstyle,
                                        conditions[id]});
}

void Match::handle(PlayerId id, const MoveCommand& cmd) {
    const ZoneId previous_zone = game.get_player_zone_id(id);
    const MoveOutcome outcome = action_handler.move(id, cmd);
    send(outcome.events);
    if (outcome.result == MoveResult::CHANGED_ZONE) {
        on_zone_changed(id, previous_zone);
    } else if (outcome.result == MoveResult::MOVED) {
        // al jugador: si se alejó del cofre que tenía abierto, se cierra.
        send(chest_handler.on_player_moved(id));
    }
}

void Match::handle(PlayerId id, const DisconnectCommand&) {
    hairstyles.erase(id);
    conditions.erase(id);
    chat_handler.remove_player(id);
    send(gift_handler.remove_player(id));
    chest_handler.remove_player(id);
    center_handler.remove_player(id);
    market.remove_player(id);
    const auto eventos = game.remove_player(id);
    // a todos los jugadores: el jugador se fue de la partida.
    pending.push_back(PlayerLeftEvent{id});
    pending.insert(pending.end(), eventos.begin(), eventos.end());
    send_new_day_state(eventos);
}

void Match::handle(PlayerId id, const ConfirmNextDayCommand&) {
    const auto eventos = game.confirm_next_day(id);
    // a todos los jugadores: si confirmaron todos, empezó el día nuevo.
    pending.insert(pending.end(), eventos.begin(), eventos.end());
    send_new_day_state(eventos);
}

void Match::handle(PlayerId id, const UseItemCommand& cmd) {
    // Antes de usarla: si la acción lo deja sin energía, igual la usó.
    if (const std::optional<TargetedEvent> accion = action_handler.tool_used(id, cmd)) {
        send({*accion});
    }
    send(action_handler.use_item(id, cmd));
    // Si el golpe mató a un enemigo, puede haberse completado el set de pelea.
    send(center_handler.announce_new_completions());
}

void Match::handle(PlayerId id, const InteractCommand& cmd) {
    // Un click sobre un cofre lo abre; si no hay cofre, es una interacción común.
    if (const auto cofre = chest_handler.open(id, cmd.target)) {
        send(*cofre);
        return;
    }
    // Un click sobre el centro comunitario saluda y dice cómo donar.
    if (const auto centro = center_handler.greet(id, cmd.target)) {
        send(*centro);
        return;
    }
    send(action_handler.interact(id, cmd));
}

void Match::handle(PlayerId id, const ChestMoveCommand& cmd) { send(chest_handler.move(id, cmd)); }

void Match::handle(PlayerId id, const CloseChestCommand&) { chest_handler.close(id); }

void Match::handle(PlayerId, const EnableMultiplayerCommand&) { enable_multiplayer(); }

void Match::enable_multiplayer() {
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (multiplayer) {
            return;
        }
        multiplayer = true;
    }
    // a todos: ahora se puede invitar con el código.
    pending.push_back(ChatMessageEvent{.kind = ChatKind::SYSTEM,
                                       .from = "",
                                       .text = "La partida ahora es multijugador: compartí el "
                                               "código para que se unan otros."});
}

void Match::handle(PlayerId id, const ChatCommand& cmd) {
    const ZoneId antes = game.get_player_zone_id(id);
    send(chat_handler.handle(id, cmd.text));
    // Un cheat lo puede llevar a otra zona (/cheat bajar).
    if (!(game.get_player_zone_id(id) == antes)) {
        on_zone_changed(id, antes);
    }
}

void Match::on_zone_changed(PlayerId id, ZoneId antes) {
    const ZoneId zone = game.get_player_zone_id(id);
    // set de pelea: entró o salió de una sala de la mina (puede completarse).
    send(center_handler.on_zone_changed(id, antes, zone));
    // al jugador: la zona nueva, antes que su posición nueva.
    broadcaster.send_to(id, ZoneEvent{game.get_player_zone(id)});
    // al jugador: si entró a la mina, las rocas, los enemigos y el loot de ese nivel.
    if (zone.kind == ZoneKind::CAVE) {
        broadcaster.send_to(id, game.get_rocks(zone));
        broadcaster.send_to(id, game.get_enemies(zone));
        broadcaster.send_to(id, game.get_loot(zone));
        broadcaster.send_to(id, game.get_flames(zone));
        broadcaster.send_to(id, game.get_mine_chests(zone));
        broadcaster.send_to(id, game.get_blood(zone));
    }
    // a todos los jugadores: dónde apareció.
    pending.push_back(PlayerMovedEvent{id, game.get_player_position(id), zone});
    // al jugador: se fue de la zona del cofre que tenía abierto, se cierra.
    send(chest_handler.on_player_moved(id));
}

MatchSaveData Match::get_save_data() {
    std::lock_guard<std::mutex> lock(mutex);

    MatchSaveData data{.code = code,
                       .game = game.get_save_data(),
                       .player_ids = {},
                       .hairstyles = {},
                       .multiplayer = multiplayer};

    std::set<PlayerId> saved_ids;

    for (const auto& player: data.game.players) {
        saved_ids.insert(player.id);
    }

    for (const auto& pair: player_ids) {
        if (saved_ids.count(pair.second) > 0) {
            data.player_ids.emplace(pair.first, pair.second);
            const auto hairstyle = saved_hairstyles.find(pair.first);
            if (hairstyle != saved_hairstyles.end()) {
                data.hairstyles.emplace(pair.first, hairstyle->second);
            }
        }
    }

    return data;
}

std::optional<SavedGameInfo> Match::get_saved_game_info(const std::string& player_name) {
    std::lock_guard<std::mutex> lock(mutex);
    const auto character = player_ids.find(player_name);
    if (character == player_ids.end()) {
        return std::nullopt;
    }
    const auto hairstyle = saved_hairstyles.find(player_name);
    // Multijugador: si alguien tocó "Código Multiplayer" (enable_multiplayer).
    return SavedGameInfo{code, name, player_name,
                         hairstyle == saved_hairstyles.end() ? HairstyleId{0} : hairstyle->second,
                         multiplayer};
}

void Match::save_game() {
    try {
        std::filesystem::create_directories("saves");
        const std::filesystem::path path = std::filesystem::path("saves") / (code + ".json");
        GameStorage::save(get_save_data(), path.string());
    } catch (const std::exception&) {
        throw SaveFileError("No se pudo guardar la partida");
    }
}

void Match::handle(PlayerId id, const OfferGiftCommand& cmd) { send(gift_handler.offer(id, cmd)); }

void Match::handle(PlayerId id, const AnswerGiftCommand& cmd) {
    send(gift_handler.answer(id, cmd));
}

void Match::send(const std::vector<TargetedEvent>& events) {
    for (const TargetedEvent& targeted: events) {
        if (targeted.recipient) {
            broadcaster.send_to(*targeted.recipient, targeted.event);
        } else {
            pending.push_back(targeted.event);
        }
    }
}

void Match::send_new_day_state(const std::vector<ServerMessage>& eventos) {
    const bool new_day = std::any_of(eventos.begin(), eventos.end(), [](const ServerMessage& e) {
        return std::holds_alternative<NewDayEvent>(e);
    });
    if (!new_day) {
        return;
    }
    try {
        save_game();
    } catch (const SaveFileError&) {
        pending.push_back(ChatMessageEvent{.kind = ChatKind::SYSTEM,
                                           .from = "",
                                           .text = "No se pudo guardar la partida. El juego "
                                                   "continúa, pero este día no quedó guardado"});
    }
    for (const auto& [player_id, pos]: game.get_players_positions()) {
        // a cada jugador: su vida y energía (descansó) y la zona donde se despertó,
        // antes que su posición (como al cambiar de zona caminando).
        broadcaster.send_to(player_id, game.get_status(player_id));
        broadcaster.send_to(player_id, ZoneEvent{game.get_player_zone(player_id)});
        // a todos los jugadores: dónde se despertó (en su cama o frente a la cabaña).
        pending.push_back(PlayerMovedEvent{player_id, pos, game.get_player_zone_id(player_id)});
        // al jugador: se despertó en otro lado, lejos del cofre que tenía abierto.
        send(chest_handler.on_player_moved(player_id));
    }
}

void Match::send_condition_changes() {
    for (auto& [player_id, last_sent]: conditions) {
        const PlayerCondition now = game.get_player_condition(player_id);
        if (now != last_sent) {
            last_sent = now;
            // a todos los jugadores (también a él): cómo dibujarlo.
            pending.push_back(PlayerConditionEvent{player_id, now});
        }
    }
}

// Llamados desde el hilo de cada ClientHandler

JoinResult Match::add_player(Queue<ServerMessage>& event_queue, const std::string& player_name,
                             HairstyleId hairstyle) {
    std::lock_guard<std::mutex> lock(mutex);
    const auto existing = player_ids.find(player_name);
    PlayerId id;
    if (existing != player_ids.end()) {
        id = existing->second;
        if (connected_ids.count(id) > 0) {
            throw ClientAlreadyInGameError();
        }
        // Un personaje que ya existía vuelve con su peinado.
        const auto guardado = saved_hairstyles.find(player_name);
        if (guardado != saved_hairstyles.end()) {
            hairstyle = guardado->second;
        }
    } else {
        if (!player_ids.empty() && !multiplayer) {
            throw GameNotMultiplayerError();
        }
        if (player_ids.size() >= max_players) {
            throw GameFullError();
        }
        id = take_free_id();
        player_ids.emplace(player_name, id);
    }
    saved_hairstyles[player_name] = hairstyle;
    connected_ids.insert(id);
    broadcaster.add(id, event_queue);
    command_queue.push(PlayerCommand{id, JoinCommand{"", player_name, hairstyle}});
    return {id, command_queue, *this};
}

void Match::remove_player(PlayerId id) {
    std::lock_guard<std::mutex> lock(mutex);
    connected_ids.erase(id);
    broadcaster.remove(id);
    command_queue.push(PlayerCommand{id, DisconnectCommand{}});
}

const std::string& Match::get_code() const { return code; }
