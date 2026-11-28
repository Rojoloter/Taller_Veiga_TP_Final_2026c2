#include "server/network/server_protocol.h"

#include <string>
#include <utility>
#include <variant>

#include "common/map/zone_io.h"
#include "common/messages/types.h"
#include "common/network/byte_io.h"

#include "server/server_error.h"

namespace {

// Serialización de cada evento: [opcode][campos...].

Encoder encode(const PlayerJoinedEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::PLAYER_JOINED))
            .put_u8(event.id)
            .put_i16(event.pos.x)
            .put_i16(event.pos.y);
    put_zone_id(message, event.zone);
    message.put_u8(event.hairstyle).put_u8(static_cast<uint8_t>(event.condition));
    return message;
}

Encoder encode(const PlayerMovedEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::PLAYER_MOVED))
            .put_u8(event.id)
            .put_i16(event.pos.x)
            .put_i16(event.pos.y);
    put_zone_id(message, event.zone);
    return message;
}

Encoder encode(const PlayerLeftEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::PLAYER_LEFT)).put_u8(event.id);
    return message;
}

Encoder encode(const JoinedEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::JOINED)).put_u8(event.id).put_string(event.inv_code);
    return message;
}

Encoder encode(const LobbyErrorEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::LOBBY_ERROR)).put_string(event.reason);
    return message;
}
Encoder encode(const TimeUpdatedEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::TIME_UPDATED))
            .put_u16(event.day)
            .put_u16(event.minute_of_day);
    return message;
}

// [opcode][item u8, cantidad u8, calidad u8] x INVENTORY_SLOTS
// Un casillero de inventario o de cofre: [item u8, cantidad u8, calidad u8].
void put_slot(Encoder& message, const InventorySlot& slot) {
    message.put_u8(static_cast<uint8_t>(slot.item))
            .put_u8(slot.quantity)
            .put_u8(static_cast<uint8_t>(slot.quality));
}

Encoder encode(const InventoryUpdatedEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::INVENTORY_UPDATED));
    for (const InventorySlot& slot: event.inventory_slots) {
        put_slot(message, slot);
    }
    return message;
}

// [opcode] + CHEST_SLOTS casilleros como en INVENTORY_UPDATED.
Encoder encode(const ChestContentsEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::CHEST_CONTENTS));
    for (const InventorySlot& slot: event.contents) {
        put_slot(message, slot);
    }
    return message;
}

Encoder encode(const ChestClosedEvent&) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::CHEST_CLOSED));
    return message;
}

Encoder encode(const DayEndedEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::DAY_ENDED))
            .put_u16(static_cast<uint16_t>(event.dia))
            .put_u8(static_cast<uint8_t>(event.reason));
    return message;
}

Encoder encode(const NewDayEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::NEW_DAY)).put_u16(static_cast<uint16_t>(event.dia));
    return message;
}

// [opcode][cantidad u16] + por animal: [id u16][tipo u8][x i16][y i16][tiene producto u8]
Encoder encode(const AnimalsEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::ANIMALS))
            .put_u16(static_cast<uint16_t>(event.animals.size()));
    for (const AnimalInfo& animal: event.animals) {
        message.put_u16(animal.id)
                .put_u8(static_cast<uint8_t>(animal.kind))
                .put_i16(animal.pos.x)
                .put_i16(animal.pos.y)
                .put_u8(animal.has_product ? 1 : 0);
    }
    return message;
}

Encoder encode(const FurnitureEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::FURNITURE))
            .put_u16(static_cast<uint16_t>(event.furniture.size()));
    for (const FurnitureInfo& mueble: event.furniture) {
        message.put_u8(static_cast<uint8_t>(mueble.type))
                .put_i16(mueble.pos.x)
                .put_i16(mueble.pos.y)
                .put_u8(static_cast<uint8_t>(mueble.zone));
    }
    return message;
}

// [opcode][granja][pueblo], cada zona como en ZONE.
Encoder encode(const WorldMapEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::WORLD_MAP));
    put_zone(message, event.farm);
    put_zone(message, event.town);
    return message;
}

Encoder encode(const ZoneEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::ZONE));
    put_zone(message, event.zone);
    return message;
}

Encoder encode(const SoilUpdatedEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::SOIL_UPDATED))
            .put_i16(event.pos.x)
            .put_i16(event.pos.y)
            .put_u8(event.treated)
            .put_u8(event.has_crop)
            .put_u8(event.needs_watering)
            .put_u8(event.ready)
            .put_u8(static_cast<uint8_t>(event.crop));
    return message;
}

Encoder encode(const ChatMessageEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::CHAT_MESSAGE))
            .put_u8(static_cast<uint8_t>(event.kind))
            .put_string(event.from)
            .put_string(event.text);
    return message;
}

Encoder encode(const PlayerStatusEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::PLAYER_STATUS))
            .put_u16(event.health)
            .put_u16(event.max_health)
            .put_u16(event.energy)
            .put_u16(event.max_energy)
            .put_u32(event.gold);
    return message;
}

// [opcode][id u8][objeto u8][x i16][y i16]
Encoder encode(const PlayerActionEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::PLAYER_ACTION))
            .put_u8(event.id)
            .put_u8(static_cast<uint8_t>(event.item))
            .put_i16(event.target.x)
            .put_i16(event.target.y);
    return message;
}

// [opcode][id u8][condición u8]
Encoder encode(const PlayerConditionEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::PLAYER_CONDITION))
            .put_u8(event.id)
            .put_u8(static_cast<uint8_t>(event.condition));
    return message;
}

// [opcode][de u8][nombre string][objeto u8][cantidad u8][calidad u8]
Encoder encode(const GiftOfferedEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::GIFT_OFFERED))
            .put_u8(event.from)
            .put_string(event.from_name)
            .put_u8(static_cast<uint8_t>(event.item))
            .put_u8(event.quantity)
            .put_u8(static_cast<uint8_t>(event.quality));
    return message;
}

Encoder encode(const GiftClosedEvent&) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::GIFT_CLOSED));
    return message;
}

Encoder encode(const RocksEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::ROCKS))
            .put_u8(event.level)
            .put_u16(static_cast<uint16_t>(event.rocks.size()));
    for (const RockInfo& rock: event.rocks) {
        message.put_i16(rock.pos.x).put_i16(rock.pos.y).put_u8(static_cast<uint8_t>(rock.mineral));
    }
    return message;
}

// [opcode][nivel u8][cantidad u16] + por enemigo:
// [id u16][tipo u8][x i16][y i16][vivo u8][vida u16][vida máxima u16][atacando u8]
Encoder encode(const EnemiesEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::ENEMIES))
            .put_u8(event.level)
            .put_u16(static_cast<uint16_t>(event.enemies.size()));
    for (const EnemyInfo& enemy: event.enemies) {
        message.put_u16(enemy.id)
                .put_u8(static_cast<uint8_t>(enemy.type))
                .put_i16(enemy.pos.x)
                .put_i16(enemy.pos.y)
                .put_u8(enemy.alive ? 1 : 0)
                .put_u16(enemy.health)
                .put_u16(enemy.max_health)
                .put_u8(enemy.attacking ? 1 : 0);
    }
    return message;
}

Encoder encode(const LootEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::LOOT))
            .put_u8(event.level)
            .put_u16(static_cast<uint16_t>(event.drops.size()));
    for (const Position& drop: event.drops) {
        message.put_i16(drop.x).put_i16(drop.y);
    }
    return message;
}

Encoder encode(const FlamesEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::FLAMES))
            .put_u8(event.level)
            .put_u16(static_cast<uint16_t>(event.flames.size()));
    for (const FlameInfo& flame: event.flames) {
        message.put_i16(flame.pos.x).put_i16(flame.pos.y).put_u8(static_cast<uint8_t>(flame.color));
    }
    return message;
}

Encoder encode(const GameCompletedEvent&) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::GAME_COMPLETED));
    return message;
}

Encoder encode(const MineChestsEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::MINE_CHESTS))
            .put_u8(event.level)
            .put_u16(static_cast<uint16_t>(event.chests.size()));
    for (const MineChestInfo& chest: event.chests) {
        message.put_i16(chest.pos.x).put_i16(chest.pos.y).put_u8(chest.opened ? 1 : 0);
    }
    return message;
}

Encoder encode(const BloodEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::BLOOD))
            .put_u8(event.level)
            .put_u16(static_cast<uint16_t>(event.stains.size()));
    for (const Position& stain: event.stains) {
        message.put_i16(stain.x).put_i16(stain.y);
    }
    return message;
}

Encoder encode(const MapsEvent& event) {
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::MAPS))
            .put_u16(static_cast<uint16_t>(event.names.size()));
    for (const std::string& name: event.names) {
        message.put_string(name);
    }
    return message;
}

// [opcode][cantidad u16] + por personaje: [código][partida][nombre][peinado u8][multiplayer u8].
Encoder encode(const SavedGamesEvent& event) {
    if (event.games.size() > UINT16_MAX) {
        throw SaveFileError("Hay demasiados personajes para listar");
    }
    Encoder message;
    message.put_u8(static_cast<uint8_t>(Event::SAVED_GAMES))
            .put_u16(static_cast<uint16_t>(event.games.size()));
    for (const SavedGameInfo& game: event.games) {
        message.put_string(game.inv_code)
                .put_string(game.game_name)
                .put_string(game.player_name)
                .put_u8(game.hairstyle)
                .put_u8(game.multiplayer ? 1 : 0);
    }
    return message;
}

}  // namespace

bool ServerProtocol::try_receive_lobby_command(LobbyCommand& command) {
    uint8_t operation_byte = 0;
    if (!try_recv_u8(socket, operation_byte)) {
        return false;  // el cliente se fue antes de mandar un comando
    }
    switch (static_cast<Operation>(operation_byte)) {
        case Operation::JOIN: {
            std::string inv_code = recv_string(socket);
            std::string player_name = recv_string(socket);
            const HairstyleId hairstyle = recv_u8(socket);
            command = JoinCommand{std::move(inv_code), std::move(player_name), hairstyle};
            return true;
        }
        case Operation::CREATE: {
            std::string game_name = recv_string(socket);
            std::string player_name = recv_string(socket);
            const HairstyleId hairstyle = recv_u8(socket);
            std::string map_name = recv_string(socket);
            command = CreateCommand{std::move(game_name), std::move(player_name), hairstyle,
                                    std::move(map_name)};
            return true;
        }
        case Operation::LIST_MAPS:
            command = ListMapsCommand{};
            return true;
        case Operation::LIST_SAVED_GAMES: {
            // [cantidad u16] + por partida: [código][nombre del personaje].
            ListSavedGamesCommand list;
            const uint16_t count = recv_u16(socket);
            for (uint16_t i = 0; i < count; ++i) {
                SavedGameQuery query;
                query.inv_code = recv_string(socket);
                query.player_name = recv_string(socket);
                list.games.push_back(std::move(query));
            }
            command = std::move(list);
            return true;
        }
        default:
            throw InvalidOperationError();
    }
}

void ServerProtocol::send_lobby_response(const LobbyResponse& response) {
    std::visit([this](const auto& event) { send_message(socket, encode(event)); }, response);
}

ClientMessage ServerProtocol::receive_message_body(Operation operation) {
    switch (operation) {
        // JOIN y CREATE no se aceptan acá: se manejan en la fase de lobby.
        case Operation::MOVE: {
            const Direction direction = static_cast<Direction>(recv_u8(socket));
            switch (direction) {
                case Direction::UP:
                case Direction::DOWN:
                case Direction::LEFT:
                case Direction::RIGHT:
                    return MoveCommand{direction};
                default:
                    throw InvalidMovementError();
            }
        }
        case Operation::CONFIRM_NEXT_DAY:
            return ConfirmNextDayCommand{};
        case Operation::USE_ITEM: {
            const uint8_t slot = recv_u8(socket);
            const int16_t x = recv_i16(socket);
            const int16_t y = recv_i16(socket);
            if (slot >= INVENTORY_SLOTS) {
                throw InvalidOperationError();
            }
            return UseItemCommand{slot, {x, y}};
        }
        case Operation::INTERACT: {
            const int16_t x = recv_i16(socket);
            const int16_t y = recv_i16(socket);
            return InteractCommand{{x, y}};
        }
        case Operation::CHAT:
            return ChatCommand{recv_string(socket)};
        case Operation::OFFER_GIFT: {
            const uint8_t slot = recv_u8(socket);
            const PlayerId receiver = recv_u8(socket);
            const uint8_t quantity = recv_u8(socket);
            if (slot >= INVENTORY_SLOTS) {
                throw InvalidOperationError();
            }
            return OfferGiftCommand{slot, receiver, quantity};
        }
        case Operation::ANSWER_GIFT:
            return AnswerGiftCommand{recv_u8(socket) != 0};
        case Operation::CHEST_MOVE: {
            const bool to_chest = recv_u8(socket) != 0;
            const uint8_t slot = recv_u8(socket);
            const uint8_t quantity = recv_u8(socket);
            // Guardar sale de mi inventario; retirar, del cofre.
            if (slot >= (to_chest ? INVENTORY_SLOTS : CHEST_SLOTS)) {
                throw InvalidOperationError();
            }
            return ChestMoveCommand{to_chest, slot, quantity};
        }
        case Operation::CLOSE_CHEST:
            return CloseChestCommand{};
        case Operation::ENABLE_MULTIPLAYER:
            return EnableMultiplayerCommand{};
        default:
            throw InvalidOperationError();
    }
}

ClientMessage ServerProtocol::receive_message_from_client() {
    const Operation operation = static_cast<Operation>(recv_u8(socket));
    return receive_message_body(operation);
}

bool ServerProtocol::try_receive_message(ClientMessage& message) {
    uint8_t operation_byte = 0;
    if (!try_recv_u8(socket, operation_byte)) {
        return false;  // el cliente cerró limpio, entre mensajes
    }
    message = receive_message_body(static_cast<Operation>(operation_byte));
    return true;
}

void ServerProtocol::send_event_to_client(const ServerMessage& message) {
    std::visit([this](const auto& event) { send_message(socket, encode(event)); }, message);
}
