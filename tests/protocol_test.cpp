#include <variant>

#include <gtest/gtest.h>

#include "client/network/client_protocol.h"
#include "common/game/crop_type.h"
#include "common/game/mineral_type.h"
#include "common/map/map.h"
#include "common/messages/commands.h"
#include "common/messages/events.h"
#include "common/messages/lobby.h"
#include "common/messages/types.h"
#include "common/network/socket.h"
#include "server/network/server_protocol.h"

/*
 * Ida y vuelta entre los ClientProtocol y ServerProtocol reales: lo que un
 * lado serializa, el otro lo lee tal cual.
 * */

namespace {

const char* kTestPort = "18098";

struct Connection {
    Socket listener;
    ClientProtocol client;
    ServerProtocol server;

    Connection():
            listener(kTestPort),
            client(Socket("localhost", kTestPort)),
            server(listener.accept()) {}
};

}  // namespace

// --- Comandos (cliente -> servidor) ---

TEST(Protocol, MoveCommandRoundTrip) {
    Connection conn;

    conn.client.send_command_to_server(MoveCommand{Direction::LEFT});

    const ClientMessage received = conn.server.receive_message_from_client();
    const MoveCommand* move = std::get_if<MoveCommand>(&received);
    ASSERT_NE(move, nullptr);
    EXPECT_EQ(move->dir, Direction::LEFT);
}

// Si el cliente se va entre mensajes, el server ve un cierre limpio.
TEST(Protocol, ServerSeesCleanCloseBetweenMessages) {
    Connection conn;
    conn.client.send_command_to_server(MoveCommand{Direction::UP});
    conn.client.stop();

    ClientMessage msg;
    ASSERT_TRUE(conn.server.try_receive_message(msg));
    EXPECT_FALSE(conn.server.try_receive_message(msg));
}

TEST(Protocol, UseItemCommandRoundTrip) {
    Connection conn;

    conn.client.send_command_to_server(UseItemCommand{2, Position{7, -3}});
    const ClientMessage message = conn.server.receive_message_from_client();

    const UseItemCommand* use = std::get_if<UseItemCommand>(&message);
    ASSERT_NE(use, nullptr);
    EXPECT_EQ(use->slot, 2);
    EXPECT_EQ(use->target.x, 7);
    EXPECT_EQ(use->target.y, -3);
}

TEST(Protocol, InteractCommandRoundTrip) {
    Connection conn;
    conn.client.send_command_to_server(InteractCommand{{5, -2}});
    const ClientMessage message = conn.server.receive_message_from_client();
    const auto* interact = std::get_if<InteractCommand>(&message);
    ASSERT_NE(interact, nullptr);
    EXPECT_EQ(interact->target.x, 5);
    EXPECT_EQ(interact->target.y, -2);
}

TEST(Protocol, ChatCommandRoundTrip) {
    Connection conn;
    conn.client.send_command_to_server(ChatCommand{"/comprar vacas 2"});
    const ClientMessage message = conn.server.receive_message_from_client();
    const auto* chat = std::get_if<ChatCommand>(&message);
    ASSERT_NE(chat, nullptr);
    EXPECT_EQ(chat->text, "/comprar vacas 2");
}

// --- Eventos (servidor -> cliente) ---

TEST(Protocol, GameEventsRoundTrip) {
    Connection conn;

    conn.server.send_event_to_client(
            PlayerJoinedEvent{1, Position{10, -20}, ZoneId{ZoneKind::TOWN}, 5});
    conn.server.send_event_to_client(
            PlayerMovedEvent{1, Position{11, -20}, ZoneId{ZoneKind::CAVE, 7}});
    conn.server.send_event_to_client(PlayerLeftEvent{1});

    const ServerMessage first = conn.client.receive_event_from_server();
    const PlayerJoinedEvent* joined = std::get_if<PlayerJoinedEvent>(&first);
    ASSERT_NE(joined, nullptr);
    EXPECT_EQ(joined->id, 1);
    EXPECT_EQ(joined->pos.x, 10);
    EXPECT_EQ(joined->pos.y, -20);
    EXPECT_EQ(joined->zone, (ZoneId{ZoneKind::TOWN}));
    EXPECT_EQ(joined->hairstyle, 5);

    const ServerMessage second = conn.client.receive_event_from_server();
    const PlayerMovedEvent* moved = std::get_if<PlayerMovedEvent>(&second);
    ASSERT_NE(moved, nullptr);
    EXPECT_EQ(moved->id, 1);
    EXPECT_EQ(moved->pos.x, 11);
    EXPECT_EQ(moved->pos.y, -20);
    EXPECT_EQ(moved->zone, (ZoneId{ZoneKind::CAVE, 7}));

    const ServerMessage third = conn.client.receive_event_from_server();
    const PlayerLeftEvent* left = std::get_if<PlayerLeftEvent>(&third);
    ASSERT_NE(left, nullptr);
    EXPECT_EQ(left->id, 1);
}

TEST(Protocol, ZoneEventRoundTrip) {
    Connection conn;
    Zone zone(ZoneKind::FARM, 12, 8);
    zone.set_ground(3, 2, GroundType::WATER);
    zone.set_ground(11, 7, GroundType::PATH);
    zone.add_object({ObjectType::CABIN, 0, 0});  // 5x6
    zone.add_object({ObjectType::TREE, 8, 1});

    conn.server.send_event_to_client(ZoneEvent{zone});
    const ServerMessage message = conn.client.receive_event_from_server();

    const ZoneEvent* event = std::get_if<ZoneEvent>(&message);
    ASSERT_NE(event, nullptr);
    const Zone& received = event->zone;
    EXPECT_EQ(received.get_kind(), ZoneKind::FARM);
    EXPECT_EQ(received.get_width(), 12);
    EXPECT_EQ(received.get_height(), 8);
    EXPECT_EQ(received.get_ground(3, 2), GroundType::WATER);
    EXPECT_EQ(received.get_ground(11, 7), GroundType::PATH);
    EXPECT_EQ(received.get_ground(0, 7), GroundType::GRASS);
    EXPECT_EQ(received.get_objects().size(), 2u);
    EXPECT_EQ(received.count(ObjectType::CABIN), 1u);
    EXPECT_EQ(received.count(ObjectType::TREE), 1u);
}

TEST(Protocol, SoilUpdatedEventRoundTrip) {
    Connection conn;

    conn.server.send_event_to_client(
            SoilUpdatedEvent{{4, 6}, true, true, false, true, CropType::POTATO});
    const ServerMessage message = conn.client.receive_event_from_server();

    const SoilUpdatedEvent* soil = std::get_if<SoilUpdatedEvent>(&message);
    ASSERT_NE(soil, nullptr);
    EXPECT_EQ(soil->pos.x, 4);
    EXPECT_EQ(soil->pos.y, 6);
    EXPECT_TRUE(soil->treated);
    EXPECT_TRUE(soil->has_crop);
    EXPECT_FALSE(soil->needs_watering);
    EXPECT_TRUE(soil->ready);
    EXPECT_EQ(soil->crop, CropType::POTATO);
}

// El inventario viaja con la calidad de cada objeto (los cultivos la tienen,
// el resto va con NONE).
TEST(Protocol, InventoryUpdatedEventRoundTrip) {
    Connection conn;
    InventoryUpdatedEvent enviado;
    enviado.inventory_slots[0] = InventorySlot{ItemType::SHOVEL, 1, ItemQuality::NONE};
    enviado.inventory_slots[4] = InventorySlot{ItemType::STRAWBERRY, 12, ItemQuality::INCREDIBLE};
    enviado.inventory_slots[8] = InventorySlot{ItemType::CHEST, 2, ItemQuality::NONE};
    // El último ItemType: si el cliente no lo conoce, se desconectaría al recibirlo.
    enviado.inventory_slots[6] = InventorySlot{ItemType::PAINTING, 1, ItemQuality::NONE};

    conn.server.send_event_to_client(enviado);
    const ServerMessage message = conn.client.receive_event_from_server();

    const InventoryUpdatedEvent* recibido = std::get_if<InventoryUpdatedEvent>(&message);
    ASSERT_NE(recibido, nullptr);
    for (size_t i = 0; i < INVENTORY_SLOTS; ++i) {
        EXPECT_EQ(recibido->inventory_slots[i].item, enviado.inventory_slots[i].item) << i;
        EXPECT_EQ(recibido->inventory_slots[i].quantity, enviado.inventory_slots[i].quantity) << i;
        EXPECT_EQ(recibido->inventory_slots[i].quality, enviado.inventory_slots[i].quality) << i;
    }
}

TEST(Protocol, ChatMessageEventRoundTrip) {
    Connection conn;
    conn.server.send_event_to_client(ChatMessageEvent{ChatKind::PRIVATE, "Pandamos", "hola"});
    const ServerMessage message = conn.client.receive_event_from_server();
    const auto* chat = std::get_if<ChatMessageEvent>(&message);
    ASSERT_NE(chat, nullptr);
    EXPECT_EQ(chat->kind, ChatKind::PRIVATE);
    EXPECT_EQ(chat->from, "Pandamos");
    EXPECT_EQ(chat->text, "hola");
}

TEST(Protocol, PlayerStatusEventRoundTrip) {
    Connection conn;
    conn.server.send_event_to_client(PlayerStatusEvent{80, 100, 9, 125, 70000});
    const ServerMessage message = conn.client.receive_event_from_server();
    const auto* status = std::get_if<PlayerStatusEvent>(&message);
    ASSERT_NE(status, nullptr);
    EXPECT_EQ(status->health, 80);
    EXPECT_EQ(status->max_health, 100);
    EXPECT_EQ(status->energy, 9);
    EXPECT_EQ(status->max_energy, 125);
    EXPECT_EQ(status->gold, 70000u);  // más que un u16: tiene que viajar como u32
}

// --- Lobby ---

// El lobby de punta a punta: el CREATE llega al server (con el mapa elegido),
// y el LOBBY_ERROR y el JOINED llegan al cliente.
TEST(Protocol, LobbyRoundTrip) {
    Connection conn;

    conn.client.send_lobby_command(CreateCommand{"Mi granja", "personaje2", 2, "castillo"});
    LobbyCommand command;
    ASSERT_TRUE(conn.server.try_receive_lobby_command(command));
    const CreateCommand* create = std::get_if<CreateCommand>(&command);
    ASSERT_NE(create, nullptr);
    EXPECT_EQ(create->game_name, "Mi granja");
    EXPECT_EQ(create->player_name, "personaje2");
    EXPECT_EQ(create->hairstyle, 2);
    EXPECT_EQ(create->map_name, "castillo");

    conn.server.send_lobby_response(LobbyErrorEvent{"La partida está llena"});
    const LobbyResponse error_response = conn.client.receive_lobby_response();
    const LobbyErrorEvent* error = std::get_if<LobbyErrorEvent>(&error_response);
    ASSERT_NE(error, nullptr);
    EXPECT_EQ(error->reason, "La partida está llena");

    conn.server.send_lobby_response(JoinedEvent{0, "ABC123"});
    const LobbyResponse joined_response = conn.client.receive_lobby_response();
    const JoinedEvent* joined = std::get_if<JoinedEvent>(&joined_response);
    ASSERT_NE(joined, nullptr);
    EXPECT_EQ(joined->id, 0);
    EXPECT_EQ(joined->inv_code, "ABC123");
}

// Pedir los mapas: el LIST_MAPS llega al server y la lista llega al cliente, en orden.
TEST(Protocol, ListMapsRoundTrip) {
    Connection conn;
    conn.client.send_lobby_command(ListMapsCommand{});
    LobbyCommand command;
    ASSERT_TRUE(conn.server.try_receive_lobby_command(command));
    EXPECT_NE(std::get_if<ListMapsCommand>(&command), nullptr);

    conn.server.send_lobby_response(MapsEvent{{"castillo", "default"}});
    const LobbyResponse response = conn.client.receive_lobby_response();
    const auto* maps = std::get_if<MapsEvent>(&response);
    ASSERT_NE(maps, nullptr);
    ASSERT_EQ(maps->names.size(), 2u);
    EXPECT_EQ(maps->names[0], "castillo");
    EXPECT_EQ(maps->names[1], "default");
}

// Preguntar por las partidas anotadas en el cliente: llegan al server con su
// código y personaje, y vuelven las que existen, con su peinado y si la
// partida es multijugador.
TEST(Protocol, ListSavedGamesRoundTrip) {
    Connection conn;
    conn.client.send_lobby_command(
            ListSavedGamesCommand{{{"ABC123", "Santi"}, {"XYZ789", "Matias"}, {"BORRAD", "Yo"}}});
    LobbyCommand command;
    ASSERT_TRUE(conn.server.try_receive_lobby_command(command));
    const auto* pregunta = std::get_if<ListSavedGamesCommand>(&command);
    ASSERT_NE(pregunta, nullptr);
    ASSERT_EQ(pregunta->games.size(), 3u);
    EXPECT_EQ(pregunta->games[0].inv_code, "ABC123");
    EXPECT_EQ(pregunta->games[0].player_name, "Santi");
    EXPECT_EQ(pregunta->games[2].inv_code, "BORRAD");
    EXPECT_EQ(pregunta->games[2].player_name, "Yo");

    conn.server.send_lobby_response(SavedGamesEvent{{
            SavedGameInfo{"ABC123", "Mi granja", "Santi", 3, true},
            SavedGameInfo{"XYZ789", "Otra", "Matias", 0, false},
    }});
    const LobbyResponse response = conn.client.receive_lobby_response();
    const auto* saved = std::get_if<SavedGamesEvent>(&response);
    ASSERT_NE(saved, nullptr);
    ASSERT_EQ(saved->games.size(), 2u);
    EXPECT_EQ(saved->games[0].inv_code, "ABC123");
    EXPECT_EQ(saved->games[0].game_name, "Mi granja");
    EXPECT_EQ(saved->games[0].player_name, "Santi");
    EXPECT_EQ(saved->games[0].hairstyle, 3);
    EXPECT_TRUE(saved->games[0].multiplayer);
    EXPECT_EQ(saved->games[1].player_name, "Matias");
    EXPECT_FALSE(saved->games[1].multiplayer);
}

// El mapa general viaja con la granja y el pueblo enteros (suelo y objetos).
TEST(Protocol, WorldMapEventRoundTrip) {
    Connection conn;
    Zone granja(ZoneKind::FARM, 6, 4);
    granja.set_ground(1, 2, GroundType::WATER);
    granja.add_object({ObjectType::TREE, 3, 0});
    Zone pueblo(ZoneKind::TOWN, 8, 5);
    pueblo.add_object({ObjectType::MINE_ENTRANCE, 7, 4});

    conn.server.send_event_to_client(WorldMapEvent{granja, pueblo});
    const ServerMessage message = conn.client.receive_event_from_server();

    const auto* mundo = std::get_if<WorldMapEvent>(&message);
    ASSERT_NE(mundo, nullptr);
    EXPECT_EQ(mundo->farm.get_kind(), ZoneKind::FARM);
    EXPECT_EQ(mundo->farm.get_width(), 6);
    EXPECT_EQ(mundo->farm.get_ground(1, 2), GroundType::WATER);
    EXPECT_EQ(mundo->farm.count(ObjectType::TREE), 1u);
    EXPECT_EQ(mundo->town.get_kind(), ZoneKind::TOWN);
    EXPECT_EQ(mundo->town.get_height(), 5);
    EXPECT_EQ(mundo->town.count(ObjectType::MINE_ENTRANCE), 1u);
}

// Los animales viajan con su id, tipo, posición y si tienen algo para recolectar.
TEST(Protocol, AnimalsEventRoundTrip) {
    Connection conn;
    const AnimalsEvent enviado{{AnimalInfo{0, AnimalKind::COW, Position{12, 7}, true},
                                AnimalInfo{3, AnimalKind::CHICKEN, Position{14, 9}, false}}};

    conn.server.send_event_to_client(enviado);
    const ServerMessage message = conn.client.receive_event_from_server();

    const auto* recibido = std::get_if<AnimalsEvent>(&message);
    ASSERT_NE(recibido, nullptr);
    ASSERT_EQ(recibido->animals.size(), 2u);
    for (size_t i = 0; i < 2; ++i) {
        EXPECT_EQ(recibido->animals[i].id, enviado.animals[i].id);
        EXPECT_EQ(recibido->animals[i].kind, enviado.animals[i].kind);
        EXPECT_EQ(recibido->animals[i].pos.x, enviado.animals[i].pos.x);
        EXPECT_EQ(recibido->animals[i].pos.y, enviado.animals[i].pos.y);
        EXPECT_EQ(recibido->animals[i].has_product, enviado.animals[i].has_product);
    }
}

// Sin animales: la lista llega vacía.
TEST(Protocol, EmptyAnimalsEvent) {
    Connection conn;
    conn.server.send_event_to_client(AnimalsEvent{});
    const ServerMessage message = conn.client.receive_event_from_server();
    const auto* recibido = std::get_if<AnimalsEvent>(&message);
    ASSERT_NE(recibido, nullptr);
    EXPECT_TRUE(recibido->animals.empty());
}

// Los muebles viajan con su zona: afuera (granja) o adentro de la cabaña.
TEST(Protocol, FurnitureEventRoundTrip) {
    Connection conn;
    const FurnitureEvent enviado{{FurnitureInfo{ItemType::CHEST, Position{3, 4}, ZoneKind::FARM},
                                  FurnitureInfo{ItemType::RUG, Position{7, 2}, ZoneKind::FARM},
                                  FurnitureInfo{ItemType::BED, Position{6, 11}, ZoneKind::CABIN}}};
    conn.server.send_event_to_client(enviado);
    const ServerMessage message = conn.client.receive_event_from_server();
    const auto* recibido = std::get_if<FurnitureEvent>(&message);
    ASSERT_NE(recibido, nullptr);
    ASSERT_EQ(recibido->furniture.size(), 3u);
    for (size_t i = 0; i < 3; ++i) {
        EXPECT_EQ(recibido->furniture[i].type, enviado.furniture[i].type) << i;
        EXPECT_EQ(recibido->furniture[i].pos.x, enviado.furniture[i].pos.x) << i;
        EXPECT_EQ(recibido->furniture[i].pos.y, enviado.furniture[i].pos.y) << i;
        EXPECT_EQ(recibido->furniture[i].zone, enviado.furniture[i].zone) << i;
    }
}

TEST(Protocol, PlayerJoinedCarriesTheCondition) {
    Connection conn;
    conn.server.send_event_to_client(PlayerJoinedEvent{2, Position{1, 1}, ZoneId{ZoneKind::FARM}, 0,
                                                       PlayerCondition::UNCONSCIOUS});
    const ServerMessage message = conn.client.receive_event_from_server();
    const auto* joined = std::get_if<PlayerJoinedEvent>(&message);
    ASSERT_NE(joined, nullptr);
    EXPECT_EQ(joined->condition, PlayerCondition::UNCONSCIOUS);
}

TEST(Protocol, PlayerActionEventRoundTrip) {
    Connection conn;
    conn.server.send_event_to_client(PlayerActionEvent{3, ItemType::WATERING_CAN, {7, -2}});
    const ServerMessage message = conn.client.receive_event_from_server();
    const auto* accion = std::get_if<PlayerActionEvent>(&message);
    ASSERT_NE(accion, nullptr);
    EXPECT_EQ(accion->id, 3);
    EXPECT_EQ(accion->item, ItemType::WATERING_CAN);
    EXPECT_EQ(accion->target.x, 7);
    EXPECT_EQ(accion->target.y, -2);
}

TEST(Protocol, PlayerConditionEventRoundTrip) {
    Connection conn;
    conn.server.send_event_to_client(PlayerConditionEvent{4, PlayerCondition::UNCONSCIOUS});
    conn.server.send_event_to_client(PlayerConditionEvent{4, PlayerCondition::AWAKE});
    const ServerMessage primero = conn.client.receive_event_from_server();
    const auto* desmayo = std::get_if<PlayerConditionEvent>(&primero);
    ASSERT_NE(desmayo, nullptr);
    EXPECT_EQ(desmayo->id, 4);
    EXPECT_EQ(desmayo->condition, PlayerCondition::UNCONSCIOUS);
    const ServerMessage segundo = conn.client.receive_event_from_server();
    const auto* despierto = std::get_if<PlayerConditionEvent>(&segundo);
    ASSERT_NE(despierto, nullptr);
    EXPECT_EQ(despierto->condition, PlayerCondition::AWAKE);

    conn.server.send_event_to_client(PlayerConditionEvent{4, PlayerCondition::EXHAUSTED});
    const ServerMessage tercero = conn.client.receive_event_from_server();
    const auto* agotado = std::get_if<PlayerConditionEvent>(&tercero);
    ASSERT_NE(agotado, nullptr);
    EXPECT_EQ(agotado->condition, PlayerCondition::EXHAUSTED);
}

// --- Regalos ---

TEST(Protocol, OfferGiftCommandRoundTrip) {
    Connection conn;
    conn.client.send_command_to_server(OfferGiftCommand{5, 2, 3});
    const ClientMessage message = conn.server.receive_message_from_client();
    const auto* oferta = std::get_if<OfferGiftCommand>(&message);
    ASSERT_NE(oferta, nullptr);
    EXPECT_EQ(oferta->slot, 5);
    EXPECT_EQ(oferta->receiver, 2);
    EXPECT_EQ(oferta->quantity, 3);
}

TEST(Protocol, AnswerGiftCommandRoundTrip) {
    Connection conn;
    conn.client.send_command_to_server(AnswerGiftCommand{true});
    conn.client.send_command_to_server(AnswerGiftCommand{false});
    const ClientMessage acepta = conn.server.receive_message_from_client();
    const ClientMessage rechaza = conn.server.receive_message_from_client();
    ASSERT_NE(std::get_if<AnswerGiftCommand>(&acepta), nullptr);
    EXPECT_TRUE(std::get<AnswerGiftCommand>(acepta).accept);
    EXPECT_FALSE(std::get<AnswerGiftCommand>(rechaza).accept);
}

TEST(Protocol, GiftEventsRoundTrip) {
    Connection conn;
    conn.server.send_event_to_client(
            GiftOfferedEvent{1, "Ana", ItemType::POTATO, 3, ItemQuality::INCREDIBLE});
    conn.server.send_event_to_client(GiftClosedEvent{});
    const ServerMessage primero = conn.client.receive_event_from_server();
    const auto* regalo = std::get_if<GiftOfferedEvent>(&primero);
    ASSERT_NE(regalo, nullptr);
    EXPECT_EQ(regalo->from, 1);
    EXPECT_EQ(regalo->from_name, "Ana");
    EXPECT_EQ(regalo->item, ItemType::POTATO);
    EXPECT_EQ(regalo->quantity, 3);
    EXPECT_EQ(regalo->quality, ItemQuality::INCREDIBLE);
    const ServerMessage segundo = conn.client.receive_event_from_server();
    EXPECT_NE(std::get_if<GiftClosedEvent>(&segundo), nullptr);
}

TEST(Protocol, RocksEventRoundTrip) {
    Connection conn;
    const RocksEvent sent{
            3, {RockInfo{{4, 5}, MineralType::COAL}, RockInfo{{7, 1}, MineralType::GOLD}}};
    conn.server.send_event_to_client(sent);
    const ServerMessage message = conn.client.receive_event_from_server();
    const auto* received = std::get_if<RocksEvent>(&message);
    ASSERT_NE(received, nullptr);
    EXPECT_EQ(received->level, 3);
    ASSERT_EQ(received->rocks.size(), 2u);
    for (size_t i = 0; i < 2; ++i) {
        EXPECT_EQ(received->rocks[i].pos.x, sent.rocks[i].pos.x) << i;
        EXPECT_EQ(received->rocks[i].pos.y, sent.rocks[i].pos.y) << i;
        EXPECT_EQ(received->rocks[i].mineral, sent.rocks[i].mineral) << i;
    }
}

TEST(Protocol, EnemiesEventRoundTrip) {
    Connection conn;
    const EnemiesEvent sent{2,
                            {EnemyInfo{7, EnemyType::ORC, {4, 5}, true, 25, 40, true},
                             EnemyInfo{9, EnemyType::SKULL, {8, 1}, false}}};
    conn.server.send_event_to_client(sent);
    const ServerMessage message = conn.client.receive_event_from_server();
    const auto* received = std::get_if<EnemiesEvent>(&message);
    ASSERT_NE(received, nullptr);
    EXPECT_EQ(received->level, 2);
    ASSERT_EQ(received->enemies.size(), 2u);
    for (size_t i = 0; i < 2; ++i) {
        EXPECT_EQ(received->enemies[i].id, sent.enemies[i].id) << i;
        EXPECT_EQ(received->enemies[i].type, sent.enemies[i].type) << i;
        EXPECT_EQ(received->enemies[i].pos.x, sent.enemies[i].pos.x) << i;
        EXPECT_EQ(received->enemies[i].pos.y, sent.enemies[i].pos.y) << i;
        EXPECT_EQ(received->enemies[i].alive, sent.enemies[i].alive) << i;
        EXPECT_EQ(received->enemies[i].health, sent.enemies[i].health) << i;
        EXPECT_EQ(received->enemies[i].max_health, sent.enemies[i].max_health) << i;
        EXPECT_EQ(received->enemies[i].attacking, sent.enemies[i].attacking) << i;
    }
}

TEST(Protocol, LootEventRoundTrip) {
    Connection conn;
    const LootEvent sent{3, {Position{4, 5}, Position{7, 1}}};
    conn.server.send_event_to_client(sent);
    const ServerMessage message = conn.client.receive_event_from_server();
    const auto* received = std::get_if<LootEvent>(&message);
    ASSERT_NE(received, nullptr);
    EXPECT_EQ(received->level, 3);
    ASSERT_EQ(received->drops.size(), 2u);
    for (size_t i = 0; i < 2; ++i) {
        EXPECT_EQ(received->drops[i].x, sent.drops[i].x) << i;
        EXPECT_EQ(received->drops[i].y, sent.drops[i].y) << i;
    }
}

// --- Cofres ---

TEST(Protocol, ChestCommandsRoundTrip) {
    Connection conn;
    conn.client.send_command_to_server(ChestMoveCommand{true, 4, 7});
    conn.client.send_command_to_server(ChestMoveCommand{false, 29, 1});
    conn.client.send_command_to_server(CloseChestCommand{});
    const ClientMessage guardar = conn.server.receive_message_from_client();
    const ClientMessage retirar = conn.server.receive_message_from_client();
    const ClientMessage cerrar = conn.server.receive_message_from_client();
    ASSERT_NE(std::get_if<ChestMoveCommand>(&guardar), nullptr);
    EXPECT_TRUE(std::get<ChestMoveCommand>(guardar).to_chest);
    EXPECT_EQ(std::get<ChestMoveCommand>(guardar).slot, 4);
    EXPECT_EQ(std::get<ChestMoveCommand>(guardar).quantity, 7);
    EXPECT_FALSE(std::get<ChestMoveCommand>(retirar).to_chest);
    EXPECT_EQ(std::get<ChestMoveCommand>(retirar).slot, 29);
    EXPECT_NE(std::get_if<CloseChestCommand>(&cerrar), nullptr);
}

TEST(Protocol, ChestEventsRoundTrip) {
    Connection conn;
    ChestContentsEvent enviado{};
    enviado.contents[0] = InventorySlot{ItemType::EGG, 3, ItemQuality::NONE};
    enviado.contents[29] = InventorySlot{ItemType::POTATO, 12, ItemQuality::PERFECT};
    conn.server.send_event_to_client(enviado);
    conn.server.send_event_to_client(ChestClosedEvent{});
    const ServerMessage primero = conn.client.receive_event_from_server();
    const auto* cofre = std::get_if<ChestContentsEvent>(&primero);
    ASSERT_NE(cofre, nullptr);
    EXPECT_EQ(cofre->contents[0].item, ItemType::EGG);
    EXPECT_EQ(cofre->contents[0].quantity, 3);
    EXPECT_EQ(cofre->contents[29].item, ItemType::POTATO);
    EXPECT_EQ(cofre->contents[29].quality, ItemQuality::PERFECT);
    EXPECT_EQ(cofre->contents[10].item, ItemType::NONE);
    const ServerMessage segundo = conn.client.receive_event_from_server();
    EXPECT_NE(std::get_if<ChestClosedEvent>(&segundo), nullptr);
}

TEST(Protocol, GameCompletedEventRoundTrip) {
    Connection conn;
    conn.server.send_event_to_client(GameCompletedEvent{});
    const ServerMessage message = conn.client.receive_event_from_server();
    EXPECT_NE(std::get_if<GameCompletedEvent>(&message), nullptr);
}

// --- Mina: llamas ---

TEST(Protocol, FlamesEventRoundTrip) {
    Connection conn;
    const FlamesEvent sent{
            4, {FlameInfo{{3, 2}, FlameColor::BLUE}, FlameInfo{{6, 7}, FlameColor::GREEN}}};
    conn.server.send_event_to_client(sent);
    const ServerMessage message = conn.client.receive_event_from_server();
    const auto* received = std::get_if<FlamesEvent>(&message);
    ASSERT_NE(received, nullptr);
    EXPECT_EQ(received->level, 4);
    ASSERT_EQ(received->flames.size(), 2u);
    for (size_t i = 0; i < 2; ++i) {
        EXPECT_EQ(received->flames[i].pos.x, sent.flames[i].pos.x) << i;
        EXPECT_EQ(received->flames[i].pos.y, sent.flames[i].pos.y) << i;
        EXPECT_EQ(received->flames[i].color, sent.flames[i].color) << i;
    }
}

TEST(Protocol, MineChestsEventRoundTrip) {
    Connection conn;
    const MineChestsEvent sent{5, {MineChestInfo{{2, 3}, false}, MineChestInfo{{7, 4}, true}}};
    conn.server.send_event_to_client(sent);
    const ServerMessage message = conn.client.receive_event_from_server();
    const auto* received = std::get_if<MineChestsEvent>(&message);
    ASSERT_NE(received, nullptr);
    EXPECT_EQ(received->level, 5);
    ASSERT_EQ(received->chests.size(), 2u);
    for (size_t i = 0; i < 2; ++i) {
        EXPECT_EQ(received->chests[i].pos.x, sent.chests[i].pos.x) << i;
        EXPECT_EQ(received->chests[i].pos.y, sent.chests[i].pos.y) << i;
        EXPECT_EQ(received->chests[i].opened, sent.chests[i].opened) << i;
    }
}

TEST(Protocol, BloodEventRoundTrip) {
    Connection conn;
    const BloodEvent sent{2, {Position{3, 4}, Position{7, 1}}};
    conn.server.send_event_to_client(sent);
    const ServerMessage message = conn.client.receive_event_from_server();
    const auto* received = std::get_if<BloodEvent>(&message);
    ASSERT_NE(received, nullptr);
    EXPECT_EQ(received->level, 2);
    ASSERT_EQ(received->stains.size(), 2u);
    for (size_t i = 0; i < 2; ++i) {
        EXPECT_EQ(received->stains[i].x, sent.stains[i].x) << i;
        EXPECT_EQ(received->stains[i].y, sent.stains[i].y) << i;
    }
}

// --- Multiplayer ---
TEST(Protocol, EnableMultiplayerCommandRoundTrip) {
    Connection conn;
    conn.client.send_command_to_server(EnableMultiplayerCommand{});
    const ClientMessage message = conn.server.receive_message_from_client();
    EXPECT_NE(std::get_if<EnableMultiplayerCommand>(&message), nullptr);
}
