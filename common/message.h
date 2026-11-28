#ifndef MESSAGE_H
#define MESSAGE_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <variant>
#include <vector>

#include "crop_type.h"
#include "map.h"
#include "mineral_type.h"

// Mensajes entre cliente y servidor.
//
// Cada mensaje es un struct con solo los datos que necesita. Los mensajes de
// cada dirección y fase se agrupan en un std::variant, que es el tipo que
// viaja por las colas (Queue<T> admite un único tipo).
//
// En el socket cada mensaje viaja como [opcode u8][campos...] (ver byte_io.h).
//
// Para agregar un mensaje: sumar su opcode al enum, definir su struct, sumarlo
// al variant que corresponda y serializarlo en ClientProtocol/ServerProtocol.

using PlayerId = uint8_t;
using HairstyleId = uint8_t;
enum class Direction : uint8_t {
    UP = 0,
    DOWN = 1,
    LEFT = 2,
    RIGHT = 3,
};
enum class ItemType : uint8_t {
    NONE,
    PICKAXE,
    WATERING_CAN,
    SHOVEL,
    SWORD,

    STRAWBERRY,
    GREEN_ONION,
    POTATO,
    PUMPKIN,

    STRAWBERRY_SEED,
    GREEN_ONION_SEED,
    POTATO_SEED,
    PUMPKIN_SEED,

    COAL,
    LAPIS_LAZULI,
    SILVER,
    GOLD,

    MILK,
    EGG,
    BED,
    CHEST,

    CHAIR,
    TABLE,
    LAMP,
    RUG,
    PLANT,
    BOOKCASE,
    PAINTING
};
// El último ItemType, para validar los que llegan por la red. Si se agrega uno
// al final del enum, hay que cambiarlo acá.
constexpr ItemType LAST_ITEM_TYPE = ItemType::PAINTING;

// Calidad de un objeto. Solo los cultivos cosechados tienen calidad; el resto
// (herramientas, semillas, minerales...) va con NONE.
enum class ItemQuality : uint8_t {
    NONE = 0,
    BASE = 1,        // sin particularidad visual
    GOOD = 2,        // símbolo plateado
    EXCELLENT = 3,   // símbolo dorado
    INCREDIBLE = 4,  // símbolo violeta
    PERFECT = 5,     // contorno blanco
};

struct InventorySlot {
    ItemType item = ItemType::NONE;
    uint8_t quantity = 0;
    ItemQuality quality = ItemQuality::NONE;
};

constexpr size_t INVENTORY_SLOTS = 9;
// Casilleros de un cofre (enunciado: 30 objetos distintos).
constexpr size_t CHEST_SLOTS = 30;

// Posición en baldosas (no en píxeles): el cliente la convierte al dibujar.
struct Position {
    int16_t x;
    int16_t y;
};


/*
 * Cliente -> Servidor
 * */
enum class Operation : uint8_t {
    JOIN = 1,    // El cliente quiere unirse a una partida existente.
    MOVE = 2,    // El cliente quiere moverse en una dirección.
    CREATE = 3,  // El cliente quiere crear una partida nueva.
    CONFIRM_NEXT_DAY = 4,
    USE_ITEM = 5,           // El cliente usa el objeto de un slot sobre una baldosa.
    INTERACT = 6,           // Clic sobre una baldosa sin usar un objeto.
    CHAT = 7,               // Un mensaje de chat (o un /comando).
    OFFER_GIFT = 8,         // Ofrecerle a otro jugador el objeto de un slot.
    ANSWER_GIFT = 9,        // Aceptar o rechazar el regalo que me ofrecieron.
    CHEST_MOVE = 10,        // Pasar un objeto entre mi inventario y el cofre abierto.
    CLOSE_CHEST = 11,       // Cerrar el cofre abierto.
    LIST_MAPS = 12,         // Lobby: pedir los mapas con los que se puede crear una partida.
    LIST_SAVED_GAMES = 13,  // Lobby: preguntar cuáles de mis partidas anotadas siguen existiendo.
};

// Lobby: unirse a una partida con su código de invitación.
struct JoinCommand {
    std::string inv_code;
    std::string player_name;
    HairstyleId hairstyle;
};

// Lobby: crear una partida. El código de invitación lo genera el server y
// llega en el JoinedEvent.
struct CreateCommand {
    std::string game_name;
    std::string player_name;
    HairstyleId hairstyle;
    std::string map_name;
};

// Lobby: pedir la lista de mapas (llega un MapsEvent).
struct ListMapsCommand {};

// Una partida en la que estuvo el cliente: la anota él (no hay cuentas), con el
// código de la partida y el nombre de su personaje.
struct SavedGameQuery {
    std::string inv_code;
    std::string player_name;
};

// Lobby: preguntar cuáles de las partidas que el cliente tiene anotadas siguen
// existiendo (guardadas o abiertas en el server). Llega un SavedGamesEvent solo
// con esas.
struct ListSavedGamesCommand {
    std::vector<SavedGameQuery> games;
};

struct MoveCommand {
    Direction dir;
};
struct ConfirmNextDayCommand {};
struct DisconnectCommand {};

struct UseItemCommand {
    uint8_t slot;
    Position target;  // baldosa a la que apuntó, en la zona donde está el jugador
};

struct InteractCommand {
    Position target;
};

struct ChatCommand {
    std::string text;
};

// Ofrecerle a `receiver` `quantity` unidades del objeto del slot (click sobre
// el otro jugador con el objeto elegido). Al otro le llega un GIFT_OFFERED.
struct OfferGiftCommand {
    uint8_t slot;
    PlayerId receiver;
    uint8_t quantity;
};

// La respuesta al regalo pendiente que me ofrecieron (hay uno solo a la vez).
struct AnswerGiftCommand {
    bool accept;
};

// Pasar un objeto entre mi inventario y el cofre que tengo abierto (el cofre
// se abre con un INTERACT sobre él). `to_chest`: guardar (de mi inventario,
// slot 0-8, al cofre) o retirar (del cofre, slot 0-29, a mi inventario).
struct ChestMoveCommand {
    bool to_chest;
    uint8_t slot;
    uint8_t quantity;
};

// Cerrar el cofre que tengo abierto.
struct CloseChestCommand {};

using ClientMessage =
        std::variant<JoinCommand, MoveCommand, ConfirmNextDayCommand, DisconnectCommand,
                     UseItemCommand, InteractCommand, ChatCommand, OfferGiftCommand,
                     AnswerGiftCommand, ChestMoveCommand, CloseChestCommand>;


/*
 * Lo que el cliente puede mandar durante el lobby. El lobby es sincrónico
 * (mandar y esperar la respuesta, sin Sender/Receiver), así que estos
 * mensajes no pasan por las colas y van en su propio variant.
 * */
using LobbyCommand =
        std::variant<CreateCommand, JoinCommand, ListMapsCommand, ListSavedGamesCommand>;

/*
 * Lo que el Receiver de cada cliente empuja a la cola compartida del game
 * loop. El `id` no viaja por el socket: lo completa el server según de qué
 * conexión vino el mensaje.
 * */
struct PlayerCommand {
    PlayerId id;
    ClientMessage msg;
};


/*
 * Servidor -> Cliente
 * */
enum class Event : uint8_t {
    PLAYER_JOINED = 1,
    PLAYER_MOVED = 2,
    PLAYER_LEFT = 3,
    JOINED = 4,
    LOBBY_ERROR = 5,
    TIME_UPDATED = 6,
    INVENTORY_UPDATED = 7,
    DAY_ENDED = 8,
    NEW_DAY = 9,
    ZONE = 10,  // La zona del mapa donde está el jugador (al entrar y al cambiar de zona).
    SOIL_UPDATED = 11,
    CHAT_MESSAGE = 12,   // Un mensaje para mostrar en el chat.
    PLAYER_STATUS = 13,  // Vida y energía de mi jugador.
    WORLD_MAP = 14,      // La granja y el pueblo enteros, para el mapa general (al entrar).
    ANIMALS = 15,        // Los animales de la granja (al entrar y cada vez que cambian).
    FURNITURE = 16,      // Los muebles (granja y cabaña): al entrar y al colocar uno.
    PLAYER_ACTION = 17,  // Un jugador usó una herramienta (para animarlo en todos los clientes).
    PLAYER_CONDITION = 18,  // Un jugador se desmayó o se recuperó.
    GIFT_OFFERED = 19,      // Otro jugador me ofrece un regalo: aceptar o rechazar.
    GIFT_CLOSED = 20,       // El regalo que me ofrecían ya no está (el otro se fue).
    ROCKS = 21,             // Las rocas de un nivel de la mina (al entrar y al romperse una).
    ENEMIES = 22,           // Los enemigos de un nivel de la mina (al entrar y cuando cambian).
    CHEST_CONTENTS = 23,    // El contenido del cofre que tengo abierto (al abrirlo y al cambiar).
    CHEST_CLOSED = 24,      // Se cerró el cofre que tenía abierto (me alejé).
    LOOT = 25,              // El loot en el piso de un nivel de la mina.
    GAME_COMPLETED = 26,    // Se completaron los cinco sets del centro comunitario.
    FLAMES = 27,            // Las llamas de un nivel de la mina (al aparecer, moverse o apagarse).
    MINE_CHESTS = 28,  // Los cofres abandonados de un nivel de la mina (al entrar y al abrir uno).
    BLOOD = 29,        // Las manchas de sangre de un nivel de la mina (al caer y al secarse).
    MAPS = 30,         // Lobby: los mapas con los que se puede crear una partida.
    SAVED_GAMES = 31,  // Lobby: de las partidas que preguntó el cliente, las que existen.
};
enum class DayEndReason : uint8_t { CLOCK = 0, ALL_UNCONSCIOUS = 1 };

// De dónde viene un mensaje del chat, para que el cliente lo muestre distinto.
enum class ChatKind : uint8_t {
    PUBLIC,    // de un jugador, a todos
    PRIVATE,   // de un jugador, solo a mí
    MERCHANT,  // respuesta de un comerciante
    SYSTEM,    // avisos del juego
};

struct ChatMessageEvent {
    ChatKind kind;
    std::string from;  // jugador o comerciante; vacío en SYSTEM
    std::string text;
};

// Otro jugador me ofrece un regalo. Se muestra un cartel para aceptarlo o
// rechazarlo (AnswerGiftCommand). Hay uno pendiente a la vez por jugador.
struct GiftOfferedEvent {
    PlayerId from;
    std::string from_name;  // Para el cartel ("Ana te quiere regalar...").
    ItemType item;
    uint8_t quantity;
    ItemQuality quality;
};

// El regalo que me ofrecían ya no se puede aceptar (el que lo ofrecía se fue):
// se cierra el cartel. Al responder no llega: el cliente lo cierra solo.
struct GiftClosedEvent {};

// Cómo está un jugador, para dibujarlo. No es PLAYER_STATUS (la vida y la
// energía, que solo le llegan a cada uno): esto lo ven todos.
// EXHAUSTED: con 10% de energía o menos camina a la mitad de velocidad (ver
// common/walking.h). Más adelante: SLEEPING, cuando se pueda dormir en la cama.
enum class PlayerCondition : uint8_t { AWAKE = 0, UNCONSCIOUS = 1, EXHAUSTED = 2 };

// La posición de un jugador viaja con su zona: el server manda las de todos,
// y cada cliente dibuja solo a los que están en su misma zona.
struct PlayerJoinedEvent {
    PlayerId id;
    Position pos;
    ZoneId zone;
    HairstyleId hairstyle;
    // Así el que entra ve desmayado a quien ya lo estaba.
    PlayerCondition condition = PlayerCondition::AWAKE;
};

// Un jugador usó una herramienta sobre una baldosa. Se manda a todos cada vez
// que se usa, aunque no cambie nada en el mundo (pegarle al aire, regar tierra
// seca), así todos ven la misma animación. Va el objeto y no la animación: el
// cliente decide cómo dibujarlo. El que la usó ya la animó al hacer click y lo
// ignora.
struct PlayerActionEvent {
    PlayerId id;
    ItemType item;
    Position target;  // Hacia dónde mira el personaje.
};

// Un jugador cambió de condición (se desmayó, o se recuperó al empezar el día).
// Se manda a todos, solo cuando cambia; también al propio jugador.
struct PlayerConditionEvent {
    PlayerId id;
    PlayerCondition condition;
};

struct PlayerMovedEvent {
    PlayerId id;
    Position pos;
    ZoneId zone;
};

struct PlayerLeftEvent {
    PlayerId id;
};
struct TimeUpdatedEvent {
    uint16_t day;
    uint16_t minute_of_day;
};

using Inventory = std::array<InventorySlot, INVENTORY_SLOTS>;

struct InventoryUpdatedEvent {
    Inventory inventory_slots;
};

using ChestContents = std::array<InventorySlot, CHEST_SLOTS>;

// El contenido del cofre que tengo abierto. Llega al abrirlo y cada vez que
// cambia (lo cambié yo u otro jugador que lo tiene abierto).
struct ChestContentsEvent {
    ChestContents contents;
};

// El cofre que tenía abierto se cerró (me alejé o cambié de zona): se cierra el panel.
struct ChestClosedEvent {};

// Terminó el día: el server espera que cada jugador confirme (ConfirmNextDayCommand).
struct DayEndedEvent {
    int dia;
    DayEndReason reason;
};

struct NewDayEvent {
    int dia;
};

struct ZoneEvent {
    Zone zone;
};

// El mapa general del juego: la granja y el pueblo completos, para mostrarlos
// en el mapa (tecla M) aunque el jugador esté en otra zona. Se manda una vez,
// al entrar a la partida. La mazmorra no se dibuja en el mapa: se marca su
// entrada, en el pueblo.
struct WorldMapEvent {
    Zone farm;
    Zone town;
};

enum class AnimalKind : uint8_t { COW = 0, CHICKEN = 1 };

// Un animal de la granja. El id es estable: no cambia aunque se vendan otros.
// has_product: la vaca se puede ordeñar, o la gallina tiene huevos.
struct AnimalInfo {
    uint16_t id;
    AnimalKind kind;
    Position pos;
    bool has_product;
};

// Todos los animales de la granja (son pocos: 5 vacas y 10 gallinas como mucho).
// Se manda entero al entrar a la partida y cada vez que algo cambia: se compra
// o vende un animal, uno queda listo o se recolecta su producto.
struct AnimalsEvent {
    std::vector<AnimalInfo> animals;
};

// Un mueble colocado. zone: FARM (afuera) o CABIN (adentro de la cabaña);
// el cliente dibuja solo los de la zona donde está.
struct FurnitureInfo {
    ItemType type;
    Position pos;  // esquina superior izquierda
    ZoneKind zone = ZoneKind::FARM;
};

// Todos los muebles (de la granja y de la cabaña). Se manda entero, como los animales.
struct FurnitureEvent {
    std::vector<FurnitureInfo> furniture;
};

struct SoilUpdatedEvent {
    Position pos;
    bool treated;  // tierra tratada (arada)
    bool has_crop;
    bool needs_watering;
    bool ready;
    CropType crop = CropType::STRAWBERRY;
};

struct PlayerStatusEvent {
    uint16_t health;
    uint16_t max_health;
    uint16_t energy;
    uint16_t max_energy;
    uint32_t gold = 0;
};

struct RockInfo {
    Position pos;
    MineralType mineral;
};

struct RocksEvent {
    uint8_t level;
    std::vector<RockInfo> rocks;
};

enum class EnemyType : uint8_t {
    SKELETON = 0,
    ORC = 1,
    VAMPIRE_WOMAN = 2,
    VAMPIRE_MAN = 3,
    SKULL = 4,
};

struct EnemyInfo {
    uint16_t id;
    EnemyType type;
    Position pos;
    bool alive;
    // Para la barra de vida que se dibuja sobre cada enemigo.
    uint16_t health = 0;
    uint16_t max_health = 0;
    // Está en rango de ataque cuerpo a cuerpo de algún jugador ahora mismo:
    // el cliente lo anima atacando en vez de parado quieto. La calavera (que
    // ataca a distancia) no usa este campo.
    bool attacking = false;
};

struct EnemiesEvent {
    uint8_t level;
    std::vector<EnemyInfo> enemies;
};

// Se completaron los cinco sets del centro comunitario: se terminó el juego.
// Se manda una sola vez, a todos; la partida sigue (se puede seguir jugando).
struct GameCompletedEvent {};

struct LootEvent {
    uint8_t level;
    std::vector<Position> drops;
};

enum class FlameColor : uint8_t { BLUE = 0, GREEN = 1 };

struct FlameInfo {
    Position pos;
    FlameColor color;
};

struct FlamesEvent {
    uint8_t level;
    std::vector<FlameInfo> flames;
};

struct MineChestInfo {
    Position pos;
    bool opened;
};

struct MineChestsEvent {
    uint8_t level;
    std::vector<MineChestInfo> chests;
};

struct BloodEvent {
    uint8_t level;
    std::vector<Position> stains;
};

/*
 * Lo que el game loop empuja a la cola de salida de cada cliente, y lo que
 * el cliente saca de su cola de entrada para dibujar.
 * */
using ServerMessage =
        std::variant<PlayerJoinedEvent, PlayerMovedEvent, PlayerLeftEvent, TimeUpdatedEvent,
                     InventoryUpdatedEvent, DayEndedEvent, NewDayEvent, ZoneEvent, SoilUpdatedEvent,
                     ChatMessageEvent, PlayerStatusEvent, WorldMapEvent, AnimalsEvent,
                     FurnitureEvent, PlayerActionEvent, PlayerConditionEvent, GiftOfferedEvent,
                     GiftClosedEvent, RocksEvent, EnemiesEvent, ChestContentsEvent,
                     ChestClosedEvent, LootEvent, GameCompletedEvent, FlamesEvent, MineChestsEvent,
                     BloodEvent>;

// Lobby: respuesta a un CreateCommand o JoinCommand exitoso.
struct JoinedEvent {
    PlayerId id;           // El id del jugador dentro de la partida.
    std::string inv_code;  // Código de invitación, para mostrarlo y compartirlo.
};

// Lobby: respuesta a un CreateCommand o JoinCommand que falló (código
// inexistente, partida llena...).
struct LobbyErrorEvent {
    std::string reason;
};

// Lobby: respuesta a un ListMapsCommand, con los nombres de los mapas válidos
// del server (los que se hicieron con el editor), ordenados.
struct MapsEvent {
    std::vector<std::string> names;
};

// Una entrada por personaje. Para retomarlo se usa JOIN con su código y nombre.
struct SavedGameInfo {
    std::string inv_code;
    std::string game_name;
    std::string player_name;
    HairstyleId hairstyle;  // Para mostrar la imagen del personaje.
    bool multiplayer;       // Si en la partida hay más de un personaje.
};

// Lobby: respuesta a un ListSavedGamesCommand, en el mismo orden en que se
// preguntaron. Las que no existen (o ya no tienen ese personaje) no vienen.
struct SavedGamesEvent {
    std::vector<SavedGameInfo> games;
};

/*
 * Lo que el server responde durante el lobby (ver LobbyCommand).
 * */
using LobbyResponse = std::variant<JoinedEvent, LobbyErrorEvent, MapsEvent, SavedGamesEvent>;

#endif
