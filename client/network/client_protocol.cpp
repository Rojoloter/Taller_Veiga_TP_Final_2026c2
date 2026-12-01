#include "client_protocol.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

#include "../../common/game/crop_type.h"
#include "../../common/game/furniture_rules.h"
#include "../../common/game/mineral_type.h"
#include "../../common/map/map.h"
#include "../../common/map/zone_io.h"
#include "../../common/messages/opcodes.h"
#include "../../common/messages/types.h"
#include "../../common/network/byte_io.h"

namespace {

// Serialización de cada comando: [opcode][campos...].

Encoder encode(const JoinCommand& command) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::JOIN))
            .put_string(command.inv_code)
            .put_string(command.player_name)
            .put_u8(command.hairstyle);
    return message;
}

Encoder encode(const CreateCommand& command) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::CREATE))
            .put_string(command.game_name)
            .put_string(command.player_name)
            .put_u8(command.hairstyle)
            .put_string(command.map_name);
    return message;
}

Encoder encode(const MoveCommand& command) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::MOVE)).put_u8(static_cast<uint8_t>(command.dir));
    return message;
}
Encoder encode(const ConfirmNextDayCommand&) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::CONFIRM_NEXT_DAY));
    return message;
}

Encoder encode(const UseItemCommand& command) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::USE_ITEM))
            .put_u8(command.slot)
            .put_i16(command.target.x)
            .put_i16(command.target.y);
    return message;
}

Encoder encode(const InteractCommand& command) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::INTERACT))
            .put_i16(command.target.x)
            .put_i16(command.target.y);
    return message;
}

Encoder encode(const ChatCommand& command) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::CHAT)).put_string(command.text);
    return message;
}

// [opcode][slot u8][destinatario u8][cantidad u8]
Encoder encode(const OfferGiftCommand& command) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::OFFER_GIFT))
            .put_u8(command.slot)
            .put_u8(command.receiver)
            .put_u8(command.quantity);
    return message;
}

// [opcode][acepta u8]
Encoder encode(const AnswerGiftCommand& command) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::ANSWER_GIFT)).put_u8(command.accept ? 1 : 0);
    return message;
}

// [opcode][hacia el cofre u8][slot u8][cantidad u8]
Encoder encode(const ChestMoveCommand& command) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::CHEST_MOVE))
            .put_u8(command.to_chest ? 1 : 0)
            .put_u8(command.slot)
            .put_u8(command.quantity);
    return message;
}

Encoder encode(const CloseChestCommand&) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::CLOSE_CHEST));
    return message;
}

// [opcode][cantidad u16] + por partida: [código][nombre del personaje].
Encoder encode(const ListSavedGamesCommand& command) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::LIST_SAVED_GAMES))
            .put_u16(static_cast<uint16_t>(command.games.size()));
    for (const SavedGameQuery& game: command.games) {
        message.put_string(game.inv_code).put_string(game.player_name);
    }
    return message;
}

Encoder encode(const ListMapsCommand&) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::LIST_MAPS));
    return message;
}

Encoder encode(const EnableMultiplayerCommand&) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Operation::ENABLE_MULTIPLAYER));
    return message;
}

// El DisconnectCommand lo genera el server cuando un cliente se va: nunca
// viaja por el socket.
Encoder encode(const DisconnectCommand&) { throw std::logic_error("MENSAJE DESCONOCIDO"); }

// Un casillero de inventario o de cofre: [item u8, cantidad u8, calidad u8].
InventorySlot recv_slot(Socket& socket) {
    InventorySlot slot;
    const uint8_t item = recv_u8(socket);
    if (item > static_cast<uint8_t>(LAST_ITEM_TYPE)) {
        throw std::invalid_argument("OBJETO DESCONOCIDO");
    }
    slot.item = static_cast<ItemType>(item);
    slot.quantity = recv_u8(socket);
    const uint8_t calidad = recv_u8(socket);
    if (calidad > static_cast<uint8_t>(ItemQuality::PERFECT)) {
        throw std::invalid_argument("CALIDAD DESCONOCIDA");
    }
    slot.quality = static_cast<ItemQuality>(calidad);
    return slot;
}

PlayerCondition recv_condition(Socket& socket) {
    const uint8_t condicion = recv_u8(socket);
    if (condicion > static_cast<uint8_t>(PlayerCondition::EXHAUSTED)) {
        throw std::invalid_argument("CONDICIÓN DE JUGADOR DESCONOCIDA");
    }
    return static_cast<PlayerCondition>(condicion);
}

}  // namespace

void ClientProtocol::send_lobby_command(const LobbyCommand& command) {
    std::visit([this](const auto& cmd) { send_message(socket, encode(cmd)); }, command);
}

LobbyResponse ClientProtocol::receive_lobby_response() {
    const Event evento = static_cast<Event>(recv_u8(socket));
    switch (evento) {
        case Event::JOINED: {
            const PlayerId id = recv_u8(socket);
            std::string inv_code = recv_string(socket);
            return JoinedEvent{id, std::move(inv_code)};
        }
        case Event::LOBBY_ERROR:
            return LobbyErrorEvent{recv_string(socket)};
        case Event::MAPS: {
            MapsEvent maps;
            const uint16_t count = recv_u16(socket);
            for (uint16_t i = 0; i < count; ++i) {
                maps.names.push_back(recv_string(socket));
            }
            return maps;
        }
        case Event::SAVED_GAMES: {
            SavedGamesEvent saved;
            const uint16_t count = recv_u16(socket);
            for (uint16_t i = 0; i < count; ++i) {
                SavedGameInfo game;
                game.inv_code = recv_string(socket);
                game.game_name = recv_string(socket);
                game.player_name = recv_string(socket);
                game.hairstyle = recv_u8(socket);
                game.multiplayer = recv_u8(socket) != 0;
                saved.games.push_back(std::move(game));
            }
            return saved;
        }
        default:
            throw std::invalid_argument("EVENTO DE LOBBY DESCONOCIDO");
    }
}

void ClientProtocol::send_command_to_server(const ClientMessage& message) {
    std::visit([this](const auto& cmd) { send_message(socket, encode(cmd)); }, message);
}

ServerMessage ClientProtocol::receive_event_from_server() {
    const Event evento = static_cast<Event>(recv_u8(socket));
    switch (evento) {
        case Event::PLAYER_JOINED: {
            const PlayerId id = recv_u8(socket);
            const int16_t x = recv_i16(socket);
            const int16_t y = recv_i16(socket);
            const ZoneId zone = recv_zone_id(socket);
            const HairstyleId hairstyle = recv_u8(socket);
            const PlayerCondition condition = recv_condition(socket);
            return PlayerJoinedEvent{id, {x, y}, zone, hairstyle, condition};
        }
        case Event::PLAYER_MOVED: {
            const PlayerId id = recv_u8(socket);
            const int16_t x = recv_i16(socket);
            const int16_t y = recv_i16(socket);
            const ZoneId zone = recv_zone_id(socket);
            return PlayerMovedEvent{id, {x, y}, zone};
        }
        case Event::PLAYER_LEFT:
            return PlayerLeftEvent{recv_u8(socket)};
        case Event::TIME_UPDATED: {
            const uint16_t day = recv_u16(socket);
            const uint16_t minute_of_day = recv_u16(socket);
            return TimeUpdatedEvent{day, minute_of_day};
        }
        case Event::INVENTORY_UPDATED: {
            InventoryUpdatedEvent inventory;
            std::generate(inventory.inventory_slots.begin(), inventory.inventory_slots.end(),
                          [this]() { return recv_slot(socket); });
            return inventory;
        }
        case Event::CHEST_CONTENTS: {
            ChestContentsEvent cofre;
            std::generate(cofre.contents.begin(), cofre.contents.end(),
                          [this]() { return recv_slot(socket); });
            return cofre;
        }
        case Event::CHEST_CLOSED:
            return ChestClosedEvent{};
        case Event::GAME_COMPLETED:
            return GameCompletedEvent{};
        case Event::DAY_ENDED: {
            const uint16_t dia = recv_u16(socket);
            const uint8_t motivo = recv_u8(socket);
            if (motivo > static_cast<uint8_t>(DayEndReason::ALL_UNCONSCIOUS)) {
                throw std::invalid_argument("MOTIVO DE FIN DE DIA DESCONOCIDO");
            }
            return DayEndedEvent{dia, static_cast<DayEndReason>(motivo)};
        }
        case Event::NEW_DAY:
            return NewDayEvent{recv_u16(socket)};
        case Event::ZONE:
            return ZoneEvent{recv_zone(socket)};
        case Event::ANIMALS: {
            AnimalsEvent animales;
            const uint16_t cantidad = recv_u16(socket);
            for (uint16_t i = 0; i < cantidad; ++i) {
                const uint16_t id = recv_u16(socket);
                const uint8_t tipo = recv_u8(socket);
                if (tipo > static_cast<uint8_t>(AnimalKind::CHICKEN)) {
                    throw std::invalid_argument("ANIMAL DESCONOCIDO");
                }
                const int16_t x = recv_i16(socket);
                const int16_t y = recv_i16(socket);
                const bool tiene_producto = recv_u8(socket) != 0;
                animales.animals.push_back(
                        AnimalInfo{id, static_cast<AnimalKind>(tipo), {x, y}, tiene_producto});
            }
            return animales;
        }
        case Event::FURNITURE: {
            FurnitureEvent muebles;
            const uint16_t cantidad = recv_u16(socket);
            for (uint16_t i = 0; i < cantidad; ++i) {
                const uint8_t tipo = recv_u8(socket);
                // Tiene que ser un mueble: ni un ItemType que no existe, ni
                // otro objeto (una semilla, un mineral...).
                if (tipo > static_cast<uint8_t>(LAST_ITEM_TYPE) ||
                    !is_furniture(static_cast<ItemType>(tipo))) {
                    throw std::invalid_argument("MUEBLE DESCONOCIDO");
                }
                const int16_t x = recv_i16(socket);
                const int16_t y = recv_i16(socket);
                const uint8_t zona = recv_u8(socket);
                if (zona > static_cast<uint8_t>(ZoneKind::CABIN)) {  // El último ZoneKind.
                    throw std::invalid_argument("ZONA DE MUEBLE DESCONOCIDA");
                }
                muebles.furniture.push_back(FurnitureInfo{
                        static_cast<ItemType>(tipo), {x, y}, static_cast<ZoneKind>(zona)});
            }
            return muebles;
        }
        case Event::WORLD_MAP: {
            Zone granja = recv_zone(socket);
            Zone pueblo = recv_zone(socket);
            return WorldMapEvent{std::move(granja), std::move(pueblo)};
        }
        case Event::SOIL_UPDATED: {
            const int16_t x = recv_i16(socket);
            const int16_t y = recv_i16(socket);
            const bool treated = recv_u8(socket) != 0;
            const bool has_crop = recv_u8(socket) != 0;
            const bool needs_watering = recv_u8(socket) != 0;
            const bool ready = recv_u8(socket) != 0;
            const uint8_t crop = recv_u8(socket);
            if (crop > static_cast<uint8_t>(CropType::PUMPKIN)) {
                throw std::invalid_argument("CULTIVO DESCONOCIDO");
            }
            return SoilUpdatedEvent{{x, y},         treated, has_crop,
                                    needs_watering, ready,   static_cast<CropType>(crop)};
        }
        case Event::CHAT_MESSAGE: {
            const uint8_t kind = recv_u8(socket);
            if (kind > static_cast<uint8_t>(ChatKind::SYSTEM)) {
                throw std::invalid_argument("TIPO DE CHAT DESCONOCIDO");
            }
            std::string from = recv_string(socket);
            std::string text = recv_string(socket);
            return ChatMessageEvent{static_cast<ChatKind>(kind), std::move(from), std::move(text)};
        }
        case Event::PLAYER_STATUS: {
            const uint16_t health = recv_u16(socket);
            const uint16_t max_health = recv_u16(socket);
            const uint16_t energy = recv_u16(socket);
            const uint16_t max_energy = recv_u16(socket);
            const uint32_t gold = recv_u32(socket);
            return PlayerStatusEvent{health, max_health, energy, max_energy, gold};
        }
        case Event::PLAYER_ACTION: {
            const PlayerId id = recv_u8(socket);
            const uint8_t item = recv_u8(socket);
            if (item > static_cast<uint8_t>(LAST_ITEM_TYPE)) {
                throw std::invalid_argument("OBJETO DESCONOCIDO");
            }
            const int16_t x = recv_i16(socket);
            const int16_t y = recv_i16(socket);
            return PlayerActionEvent{id, static_cast<ItemType>(item), {x, y}};
        }
        case Event::PLAYER_CONDITION: {
            const PlayerId id = recv_u8(socket);
            return PlayerConditionEvent{id, recv_condition(socket)};
        }
        case Event::GIFT_OFFERED: {
            const PlayerId from = recv_u8(socket);
            std::string from_name = recv_string(socket);
            const uint8_t item = recv_u8(socket);
            if (item > static_cast<uint8_t>(LAST_ITEM_TYPE)) {
                throw std::invalid_argument("OBJETO DESCONOCIDO");
            }
            const uint8_t quantity = recv_u8(socket);
            const uint8_t quality = recv_u8(socket);
            if (quality > static_cast<uint8_t>(ItemQuality::PERFECT)) {
                throw std::invalid_argument("CALIDAD DESCONOCIDA");
            }
            return GiftOfferedEvent{from, std::move(from_name), static_cast<ItemType>(item),
                                    quantity, static_cast<ItemQuality>(quality)};
        }
        case Event::GIFT_CLOSED:
            return GiftClosedEvent{};
        case Event::ROCKS: {
            RocksEvent rocks;
            rocks.level = recv_u8(socket);
            const uint16_t count = recv_u16(socket);
            for (uint16_t i = 0; i < count; ++i) {
                const int16_t x = recv_i16(socket);
                const int16_t y = recv_i16(socket);
                const uint8_t mineral = recv_u8(socket);
                if (mineral > static_cast<uint8_t>(MineralType::GOLD)) {  // El último MineralType.
                    throw std::invalid_argument("MINERAL DESCONOCIDO");
                }
                rocks.rocks.push_back(RockInfo{{x, y}, static_cast<MineralType>(mineral)});
            }
            return rocks;
        }
        case Event::ENEMIES: {
            EnemiesEvent enemies;
            enemies.level = recv_u8(socket);
            const uint16_t count = recv_u16(socket);
            for (uint16_t i = 0; i < count; ++i) {
                const uint16_t id = recv_u16(socket);
                const uint8_t type = recv_u8(socket);
                if (type > static_cast<uint8_t>(EnemyType::SKULL)) {  // El último EnemyType.
                    throw std::invalid_argument("ENEMIGO DESCONOCIDO");
                }
                const int16_t x = recv_i16(socket);
                const int16_t y = recv_i16(socket);
                const bool alive = recv_u8(socket) != 0;
                const uint16_t health = recv_u16(socket);
                const uint16_t max_health = recv_u16(socket);
                const bool attacking = recv_u8(socket) != 0;
                enemies.enemies.push_back(EnemyInfo{id,
                                                    static_cast<EnemyType>(type),
                                                    {x, y},
                                                    alive,
                                                    health,
                                                    max_health,
                                                    attacking});
            }
            return enemies;
        }
        case Event::LOOT: {
            LootEvent loot;
            loot.level = recv_u8(socket);
            const uint16_t count = recv_u16(socket);
            for (uint16_t i = 0; i < count; ++i) {
                const int16_t x = recv_i16(socket);
                const int16_t y = recv_i16(socket);
                loot.drops.push_back(Position{x, y});
            }
            return loot;
        }
        case Event::FLAMES: {
            FlamesEvent flames;
            flames.level = recv_u8(socket);
            const uint16_t count = recv_u16(socket);
            for (uint16_t i = 0; i < count; ++i) {
                const int16_t x = recv_i16(socket);
                const int16_t y = recv_i16(socket);
                const uint8_t color = recv_u8(socket);
                if (color > static_cast<uint8_t>(FlameColor::GREEN)) {  // El último FlameColor.
                    throw std::invalid_argument("LLAMA DESCONOCIDA");
                }
                flames.flames.push_back(FlameInfo{{x, y}, static_cast<FlameColor>(color)});
            }
            return flames;
        }
        case Event::MINE_CHESTS: {
            MineChestsEvent chests;
            chests.level = recv_u8(socket);
            const uint16_t count = recv_u16(socket);
            for (uint16_t i = 0; i < count; ++i) {
                const int16_t x = recv_i16(socket);
                const int16_t y = recv_i16(socket);
                const bool opened = recv_u8(socket) != 0;
                chests.chests.push_back(MineChestInfo{{x, y}, opened});
            }
            return chests;
        }
        case Event::BLOOD: {
            BloodEvent blood;
            blood.level = recv_u8(socket);
            const uint16_t count = recv_u16(socket);
            for (uint16_t i = 0; i < count; ++i) {
                const int16_t x = recv_i16(socket);
                const int16_t y = recv_i16(socket);
                blood.stains.push_back(Position{x, y});
            }
            return blood;
        }
        default:
            throw std::invalid_argument("EVENTO DESCONOCIDO");
    }
}
