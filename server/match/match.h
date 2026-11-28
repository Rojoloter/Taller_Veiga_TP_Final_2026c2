#ifndef MATCH_H
#define MATCH_H
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "common/map/map.h"
#include "common/messages/commands.h"
#include "common/messages/events.h"
#include "common/messages/types.h"
#include "common/threads/queue.h"
#include "common/threads/thread.h"
#include "server/game_logic/game.h"
#include "server/persistance/match_save_data.h"

#include "server/handlers/action_handler.h"
#include "server/match/broadcaster.h"
#include "server/handlers/chat_handler.h"
#include "server/handlers/cheat_handler.h"
#include "server/handlers/chest_handler.h"
#include "server/handlers/community_center_handler.h"
#include "server/handlers/gift_handler.h"
#include "server/handlers/market.h"
#include "server/match/targeted_event.h"

class Match;

struct JoinResult {
    PlayerId id;
    Queue<PlayerCommand>& command_queue;
    Match& match;
};

// Game loop de una partida (event loop: los Receiver son los actores y
// command_queue es la cola de eventos). Cada tick procesa los comandos
// pendientes, los aplica sobre el Game y envía los eventos resultantes.
// TODO: cuando se van todos los jugadores, el Match puede terminar para que
// el GameManager la saque de memoria. La partida sigue existiendo en su
// archivo y se vuelve a cargar al retomarla.
class Match: public Thread {
    static constexpr int TICKS_PER_SECOND = 30;

    std::string code;
    std::string name;
    uint8_t max_players;
    Game game;
    Market market;
    CheatHandler cheat_handler;
    ActionHandler action_handler;
    CommunityCenterHandler center_handler;
    ChatHandler chat_handler;
    GiftHandler gift_handler;
    ChestHandler chest_handler;

    // Conserva los IDs de los personajes, aunque se desconecten
    std::map<std::string, PlayerId> player_ids;
    // Y su peinado: al retomar, el personaje vuelve con el que tenía.
    std::map<std::string, HairstyleId> saved_hairstyles;

    bool multiplayer = false;

    // La llenan los Receiver de cada cliente (push) y la vacía el loop (try_pop).
    Queue<PlayerCommand> command_queue;

    Broadcaster broadcaster;
    // Eventos generados en el tick actual; se envían todos juntos al final.
    std::vector<ServerMessage> pending;

    std::mutex mutex;
    // Los IDs de todos los personajes, incluso los desconectados
    std::set<PlayerId> reserved_ids;
    // Los IDs de los jugadores conectados actualmente
    std::set<PlayerId> connected_ids;
    // Desde dónde buscar el próximo ID que no esté reservado
    PlayerId next_id = 0;
    // Reserva y devuelve el próximo ID libre
    PlayerId take_free_id();
    std::map<PlayerId, HairstyleId> hairstyles;
    // La última condición (despierto o desmayado) que se le mandó a todos de
    // cada jugador: al final de cada tick se avisa solo lo que cambió.
    std::map<PlayerId, PlayerCondition> conditions;
    // Un tick del loop: procesa los comandos y envía los eventos del tick.
    void tick(int64_t dt_ms);
    // Saca con try_pop todos los comandos pendientes y los ejecuta.
    void process_commands();

    void handle(PlayerId id, const JoinCommand& cmd);
    void handle(PlayerId id, const MoveCommand& cmd);
    void handle(PlayerId id, const DisconnectCommand& cmd);
    void handle(PlayerId id, const ConfirmNextDayCommand& cmd);
    void handle(PlayerId id, const UseItemCommand& cmd);
    void handle(PlayerId id, const InteractCommand& cmd);
    void handle(PlayerId id, const ChatCommand& cmd);
    void handle(PlayerId id, const OfferGiftCommand& cmd);
    void handle(PlayerId id, const AnswerGiftCommand& cmd);
    void handle(PlayerId id, const ChestMoveCommand& cmd);
    void handle(PlayerId id, const CloseChestCommand& cmd);
    void handle(PlayerId id, const EnableMultiplayerCommand& cmd);

    // Manda cada evento a su destinatario: a uno solo, en el momento, o a todos al final del tick.
    void send(const std::vector<TargetedEvent>& events);
    // Si en los eventos empezó un día nuevo: le manda a cada jugador su vida y
    // energía (descansó) y la zona donde se despertó, y a todos dónde quedó cada uno.
    void send_new_day_state(const std::vector<ServerMessage>& eventos);
    // Avisa a todos qué jugadores se desmayaron o se recuperaron desde el
    // tick anterior. Así no importa la causa: gastar la energía, un golpe, un
    // cheat o el día nuevo.
    void send_condition_changes();
    // El jugador pasó de `antes` a otra zona (caminando o con un cheat): el set de
    // pelea, la zona nueva y lo que hay en ella (a él) y su posición (a todos).
    void on_zone_changed(PlayerId id, ZoneId antes);

    // Obtiene el estado para guardar desde el hilo del juego.
    MatchSaveData get_save_data();

    // Guarda el estado actual de la partida en su archivo
    void save_game();

public:
    // `config`: los valores de server.toml (sin config, los de por defecto).
    Match(const std::string& code, const std::string& name, uint8_t max_players, Map map,
          const GameConfig& config = GameConfig{});

    // Restaura una partida sin conectar todavía a ningún jugador.
    // Cómo se ve en la pantalla de retomar el personaje `player_name` de esta
    // partida, o nullopt si no está en ella.
    std::optional<SavedGameInfo> get_saved_game_info(const std::string& player_name);

    explicit Match(const MatchSaveData& data);

    // Registra la cola de eventos del cliente, le asigna un id y encola un
    // JoinCommand para que el loop lo agregue al Game.
    // Lanza error si la partida ya está llena
    JoinResult add_player(Queue<ServerMessage>& event_queue, const std::string& player_name,
                          HairstyleId hairstyle);

    // La llama el cliente antes de destruir su cola de eventos. Al volver,
    // Match ya no va a usar esa cola. Encola un DisconnectCommand para
    // que el loop lo saque del Game y avise al resto.
    void remove_player(PlayerId id);

    // Abre la partida para que se unan personajes nuevos con el código.
    void enable_multiplayer();

    void run() override;

    const std::string& get_code() const;

    Match(const Match&) = delete;
    Match& operator=(const Match&) = delete;
};

#endif
