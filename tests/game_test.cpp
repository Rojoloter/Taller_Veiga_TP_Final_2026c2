#include "server/game_logic/game.h"

#include <algorithm>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "common/game/crop_type.h"
#include "common/game/walking.h"
#include "common/map/map.h"
#include "common/messages/events.h"
#include "common/messages/types.h"
#include "server/config/game_config.h"
#include "server/game_logic/enemies/skeleton.h"
#include "server/game_logic/enemies/vampire_pair.h"
#include "server/game_logic/farm/crop_factory.h"
#include "server/server_error.h"
#include "tests/test_maps.h"

namespace {

// Milisegundos reales de una hora de juego, con la velocidad por defecto.
const int64_t ONE_HOUR_MS = 60 * GameConfig{}.ms_per_minute;

// Mueve al jugador `steps` veces en esa dirección; falla si alguna vez choca.
void walk(Game& game, PlayerId id, Direction direction, int steps) {
    for (int i = 0; i < steps; ++i) {
        ASSERT_NE(game.move_player(id, direction), MoveResult::BLOCKED);
    }
}

// Si entre los eventos hay un SoilUpdatedEvent de esa baldosa.
bool has_soil_update(const std::vector<ServerMessage>& eventos, Position tile) {
    return std::any_of(eventos.begin(), eventos.end(), [tile](const ServerMessage& e) {
        const auto* soil = std::get_if<SoilUpdatedEvent>(&e);
        return soil && soil->pos.x == tile.x && soil->pos.y == tile.y;
    });
}

}  // namespace

// --- Entrar a la partida ---

TEST(GameTest, PlayersSpawnBelowTheCabinDoor) {
    Game game("test", 2, test_map());
    const Position spawn = game.add_player(1);
    EXPECT_EQ(spawn.x, SPAWN_X);
    EXPECT_EQ(spawn.y, SPAWN_Y);
    game.add_player(2);

    auto positions = game.get_players_positions();
    ASSERT_EQ(positions.size(), 2u);
    EXPECT_EQ(positions.at(1).x, SPAWN_X);
    EXPECT_EQ(positions.at(1).y, SPAWN_Y);
    EXPECT_EQ(positions.at(2).x, SPAWN_X);
    EXPECT_EQ(positions.at(2).y, SPAWN_Y);
}

TEST(GameTest, PlayersStartInTheFarm) {
    Game game("test", 2, test_map());
    game.add_player(1);
    EXPECT_EQ(game.get_player_zone(1).get_kind(), ZoneKind::FARM);
}

TEST(GameTest, CannotExceedMaxPlayers) {
    Game game("test", 2, test_map());
    game.add_player(1);
    game.add_player(2);

    EXPECT_THROW(game.add_player(3), GameFullError);

    auto positions = game.get_players_positions();
    EXPECT_EQ(positions.size(), 2u);
    EXPECT_EQ(positions.count(3), 0u);
}

// --- Movimiento ---

TEST(GameTest, MovingOnePlayerDoesNotMoveTheOther) {
    Game game("test", 2, test_map());
    game.add_player(1);
    game.add_player(2);

    EXPECT_EQ(game.move_player(1, Direction::RIGHT), MoveResult::MOVED);
    EXPECT_EQ(game.move_player(1, Direction::DOWN), MoveResult::MOVED);

    auto positions = game.get_players_positions();
    EXPECT_EQ(positions.at(1).x, SPAWN_X + 1);
    EXPECT_EQ(positions.at(1).y, SPAWN_Y + 1);
    EXPECT_EQ(positions.at(2).x, SPAWN_X);
    EXPECT_EQ(positions.at(2).y, SPAWN_Y);
}

TEST(GameTest, CannotWalkIntoObjects) {
    Game game("test", 1, test_map());
    game.add_player(1);
    EXPECT_EQ(game.move_player(1, Direction::RIGHT), MoveResult::MOVED);  // (5, 7)

    // Arriba está la cabaña, pero no su puerta (la puerta está en x = 4).
    EXPECT_EQ(game.move_player(1, Direction::UP), MoveResult::BLOCKED);
    EXPECT_EQ(game.get_players_positions().at(1).y, SPAWN_Y);
}

TEST(GameTest, CannotWalkOnWater) {
    Map map = test_map();
    map.farm.set_ground(SPAWN_X + 1, SPAWN_Y, GroundType::WATER);
    Game game("test", 1, std::move(map));
    game.add_player(1);

    EXPECT_EQ(game.move_player(1, Direction::RIGHT), MoveResult::BLOCKED);
    EXPECT_EQ(game.get_players_positions().at(1).x, SPAWN_X);
}

TEST(GameTest, CannotLeaveTheZone) {
    Game game("test", 1, test_map());
    game.add_player(1);
    EXPECT_EQ(game.move_player(1, Direction::DOWN), MoveResult::MOVED);  // y = 8
    EXPECT_EQ(game.move_player(1, Direction::DOWN), MoveResult::MOVED);  // y = 9, el borde

    EXPECT_EQ(game.move_player(1, Direction::DOWN), MoveResult::BLOCKED);
    EXPECT_EQ(game.get_players_positions().at(1).y, 9);
}

// --- Salidas ---
// En test_map(): la puerta de la granja está en (9, 9), la del pueblo en
// (29, 14) y la entrada a la mina en (25, 14). En cada nivel de la caverna la
// salida está en (9, 9) y la escalera en (0, 0).

TEST(GameTest, FarmGateTakesYouToTown) {
    Game game("test", 1, test_map());
    game.add_player(1);                            // (4, 7)
    walk(game, 1, Direction::RIGHT, 9 - SPAWN_X);  // (9, 7)
    walk(game, 1, Direction::DOWN, 1);             // (9, 8)

    EXPECT_EQ(game.move_player(1, Direction::DOWN), MoveResult::CHANGED_ZONE);
    EXPECT_EQ(game.get_player_zone(1).get_kind(), ZoneKind::TOWN);
    EXPECT_EQ(game.get_players_positions().at(1).x, 29);  // sobre la TOWN_GATE
    EXPECT_EQ(game.get_players_positions().at(1).y, 14);
}

TEST(GameTest, TownGateTakesYouBackToTheFarm) {
    Game game("test", 1, test_map());
    game.add_player(1);
    walk(game, 1, Direction::RIGHT, 9 - SPAWN_X);
    walk(game, 1, Direction::DOWN, 2);  // al pueblo, en (29, 14)
    walk(game, 1, Direction::LEFT, 1);  // se baja de la puerta

    EXPECT_EQ(game.move_player(1, Direction::RIGHT), MoveResult::CHANGED_ZONE);
    EXPECT_EQ(game.get_player_zone(1).get_kind(), ZoneKind::FARM);
    EXPECT_EQ(game.get_players_positions().at(1).x, 9);  // sobre la FARM_GATE
    EXPECT_EQ(game.get_players_positions().at(1).y, 9);
}

TEST(GameTest, MineAndStairsTakeYouDownTheCave) {
    Game game("test", 1, test_map());
    game.add_player(1);
    walk(game, 1, Direction::RIGHT, 9 - SPAWN_X);
    walk(game, 1, Direction::DOWN, 2);  // al pueblo, en (29, 14)
    walk(game, 1, Direction::LEFT, 3);  // (26, 14)

    EXPECT_EQ(game.move_player(1, Direction::LEFT), MoveResult::CHANGED_ZONE);
    EXPECT_EQ(game.get_player_zone(1).get_kind(), ZoneKind::CAVE);  // nivel 1, en (9, 9)

    walk(game, 1, Direction::LEFT, 9);  // (0, 9)
    walk(game, 1, Direction::UP, 8);    // (0, 1)
    EXPECT_EQ(game.move_player(1, Direction::UP), MoveResult::CHANGED_ZONE);
    EXPECT_EQ(game.get_player_zone(1).get_kind(), ZoneKind::CAVE);  // nivel 2
    EXPECT_EQ(game.get_players_positions().at(1).x, 9);             // sobre su CAVE_EXIT
    EXPECT_EQ(game.get_players_positions().at(1).y, 9);
}

// La zona de cada jugador (la que viaja en PLAYER_JOINED y PLAYER_MOVED)
// distingue los niveles de la caverna, y cada jugador tiene la suya.
TEST(GameTest, EachPlayerKnowsItsZoneId) {
    Game game("test", 2, test_map());
    game.add_player(1);
    game.add_player(2);
    EXPECT_EQ(game.get_player_zone_id(1), (ZoneId{ZoneKind::FARM}));

    walk(game, 1, Direction::RIGHT, 9 - SPAWN_X);
    walk(game, 1, Direction::DOWN, 2);  // al pueblo
    walk(game, 1, Direction::LEFT, 4);  // a la caverna, nivel 1
    EXPECT_EQ(game.get_player_zone_id(1), (ZoneId{ZoneKind::CAVE, 0}));

    walk(game, 1, Direction::LEFT, 9);
    walk(game, 1, Direction::UP, 9);  // por la escalera, al nivel 2
    EXPECT_EQ(game.get_player_zone_id(1), (ZoneId{ZoneKind::CAVE, 1}));

    EXPECT_EQ(game.get_player_zone_id(2), (ZoneId{ZoneKind::FARM}));
    EXPECT_THROW(game.get_player_zone_id(3), ClientNotInGameError);
}

// --- Cabaña ---
// En test_map() la cabaña está en (1, 1) y mide 5x6: su puerta es (4, 6),
// justo arriba de donde aparecen los jugadores. El interior mide 15x15: la
// salida está en (7, 14) y se entra en (7, 13).

TEST(GameTest, WalkingIntoTheDoorEntersTheCabin) {
    Game game("test", 1, test_map());
    game.add_player(1);

    EXPECT_EQ(game.move_player(1, Direction::UP), MoveResult::CHANGED_ZONE);
    EXPECT_EQ(game.get_player_zone_id(1), (ZoneId{ZoneKind::CABIN}));
    EXPECT_EQ(game.get_player_zone(1).get_kind(), ZoneKind::CABIN);
    EXPECT_EQ(game.get_players_positions().at(1).x, 7);
    EXPECT_EQ(game.get_players_positions().at(1).y, 13);
}

TEST(GameTest, TheExitTakesYouBackToTheDoor) {
    Game game("test", 1, test_map());
    game.add_player(1);
    game.move_player(1, Direction::UP);  // adentro, en (7, 13)

    EXPECT_EQ(game.move_player(1, Direction::DOWN), MoveResult::CHANGED_ZONE);
    EXPECT_EQ(game.get_player_zone_id(1), (ZoneId{ZoneKind::FARM}));
    EXPECT_EQ(game.get_players_positions().at(1).x, SPAWN_X);
    EXPECT_EQ(game.get_players_positions().at(1).y, SPAWN_Y);
}

// --- Granja ---

// Con el paso del tiempo, un cultivo cambia (pide agua o crece) y eso se avisa.
TEST(GameTest, GrowingCropsSendSoilUpdates) {
    Game game("test", 1, test_map());
    game.add_player(1);  // sin jugadores, el reloj no avanza
    const Position tile{SPAWN_X + 1, SPAWN_Y};
    game.get_farm().treat_soil_block(tile.x, tile.y);
    game.get_farm().plant_crop(tile.x, tile.y, make_crop(CropType::POTATO));

    // En un día entero (20 horas), el cultivo tiene que cambiar alguna vez.
    bool updated = false;
    for (int hora = 0; hora < 20 && !updated; ++hora) {
        updated = has_soil_update(game.tick(ONE_HOUR_MS), tile);
    }
    EXPECT_TRUE(updated);
}

// La tierra arada sin nada plantado no cambia con el tiempo: no se manda nada.
TEST(GameTest, TilledSoilWithoutCropsSendsNothing) {
    Game game("test", 1, test_map());
    game.add_player(1);
    const Position tile{SPAWN_X + 1, SPAWN_Y};
    game.get_farm().treat_soil_block(tile.x, tile.y);

    for (int hora = 0; hora < 5; ++hora) {
        EXPECT_FALSE(has_soil_update(game.tick(ONE_HOUR_MS), tile));
    }
}

// --- Día nuevo ---

TEST(GameTest, FaintedPlayerRecoversHalf) {
    Game game("test", 1, test_map());
    game.add_player(1);
    game.spend_energy(1, game.get_status(1).energy);  // se desmaya
    game.tick(1);                                     // todos desmayados: termina el día
    game.confirm_next_day(1);
    EXPECT_EQ(game.get_status(1).energy, game.get_status(1).max_energy / 2);
}

// --- Animales ---

// Los animales aparecen agrupados al lado de la puerta de la cabaña, sobre una
// baldosa caminable y sin objetos, y nunca en la baldosa donde aparecen los jugadores.
TEST(GameTest, AnimalsAppearNextToTheCabinDoor) {
    Game game("test", 1, test_map());
    game.get_farm().add_cow();
    game.get_farm().add_chicken();

    const AnimalsEvent animales = game.get_animals();
    ASSERT_EQ(animales.animals.size(), 2u);
    for (const AnimalInfo& animal: animales.animals) {
        const int dx = animal.pos.x - SPAWN_X;
        const int dy = animal.pos.y - SPAWN_Y;
        EXPECT_LE(dx * dx + dy * dy, 2) << "lejos de la puerta";
        EXPECT_FALSE(animal.pos.x == SPAWN_X && animal.pos.y == SPAWN_Y);
        EXPECT_TRUE(test_map().farm.can_walk(animal.pos.x, animal.pos.y));
        EXPECT_FALSE(animal.has_product);
    }
    EXPECT_EQ(animales.animals[0].kind, AnimalKind::COW);
    EXPECT_EQ(animales.animals[1].kind, AnimalKind::CHICKEN);
}

// Cuando una gallina pone huevos, el tick avisa con la lista de animales.
TEST(GameTest, TickReportsWhenAnAnimalHasAProduct) {
    Game game("test", 1, test_map());
    game.add_player(1);
    game.get_farm().add_chicken();

    // Un día entero de juego de una vez: a la medianoche del juego pone un huevo.
    const std::vector<ServerMessage> eventos = game.tick(10'000'000);

    bool avisado = false;
    for (const ServerMessage& evento: eventos) {
        if (const auto* animales = std::get_if<AnimalsEvent>(&evento)) {
            avisado = true;
            EXPECT_TRUE(animales->animals.at(0).has_product);
        }
    }
    EXPECT_TRUE(avisado);
}

// La condición que ven todos los jugadores: desmayado cuando se queda sin energía.
TEST(GameTest, PlayerConditionFollowsUnconsciousness) {
    Game game{"test", 1, test_map()};
    game.add_player(1);
    EXPECT_EQ(game.get_player_condition(1), PlayerCondition::AWAKE);
    game.spend_energy(1, 1000);
    EXPECT_EQ(game.get_player_condition(1), PlayerCondition::UNCONSCIOUS);
    EXPECT_THROW(game.get_player_condition(9), ClientNotInGameError);
}

// Con 10% de energía o menos camina a la mitad de velocidad: los demás lo ven.
TEST(GameTest, LowEnergyMakesThePlayerExhausted) {
    Game game{"test", 1, test_map()};
    game.add_player(1);
    Player& jugador = game.get_player(1);
    game.spend_energy(1, jugador.get_energy() - jugador.get_max_energy() / 10 - 1);
    EXPECT_EQ(game.get_player_condition(1), PlayerCondition::AWAKE);
    game.spend_energy(1, 1);
    EXPECT_EQ(game.get_player_condition(1), PlayerCondition::EXHAUSTED);
}

// Después de un paso, el siguiente tiene que esperar a que termine (con un
// margen por la red); agotado, el doble.
TEST(GameTest, StepsCannotBeFasterThanWalking) {
    Game game{"test", 1, test_map()};
    game.add_player(1);
    Player& jugador = game.get_player(1);
    EXPECT_TRUE(jugador.can_step());
    jugador.take_step();
    EXPECT_FALSE(jugador.can_step());
    jugador.add_time(static_cast<int>(STEP_MS));
    EXPECT_TRUE(jugador.can_step());

    game.spend_energy(1, jugador.get_energy() - 1);  // Agotado.
    jugador.take_step();
    jugador.add_time(static_cast<int>(STEP_MS));
    EXPECT_FALSE(jugador.can_step());
    jugador.add_time(static_cast<int>(STEP_MS));
    EXPECT_TRUE(jugador.can_step());
}

// --- Dormir ---

namespace {

// Termina el día de una (el reloj llega a las 2 am) y el jugador da el Ok.
void end_day(Game& game) {
    game.tick(1'000'000'000);
    game.confirm_next_day(1);
}

// Entra a la cabaña (aparece en (7,13)) y pone la cama inicial (slot 4) en (6,12)-(6,13).
void place_bed(Game& game) {
    ASSERT_EQ(game.move_player(1, Direction::UP), MoveResult::CHANGED_ZONE);
    game.get_player(1).place_furniture_in(game.get_farm().get_cabin(), 4, WorldPosition{6, 12}, 1,
                                          2);
}

}  // namespace

TEST(GameTest, SleepingInYourBedRestoresEverything) {
    Game game{"test", 1, test_map()};
    game.add_player(1);
    place_bed(game);
    ASSERT_EQ(game.move_player(1, Direction::LEFT), MoveResult::MOVED);  // arriba de la cama
    game.spend_energy(1, 60);
    end_day(game);
    EXPECT_EQ(game.get_status(1).energy, game.get_status(1).max_energy);
}

// Fuera de la cama (aunque no se haya desmayado) recupera la mitad.
TEST(GameTest, OutOfBedRestoresHalf) {
    Game game{"test", 1, test_map()};
    game.add_player(1);
    game.spend_energy(1, 60);
    end_day(game);
    EXPECT_EQ(game.get_status(1).energy, game.get_status(1).max_energy / 2);
}

// Solo sirve la propia: en la cama de otro descansa la mitad.
TEST(GameTest, SomeoneElsesBedDoesNotCount) {
    Game game{"test", 2, test_map()};
    game.add_player(1);
    game.add_player(2);
    place_bed(game);  // la cama del jugador 1
    ASSERT_EQ(game.move_player(2, Direction::UP), MoveResult::CHANGED_ZONE);
    ASSERT_EQ(game.move_player(2, Direction::LEFT), MoveResult::MOVED);  // sobre la cama del 1
    game.spend_energy(2, 60);
    game.tick(1'000'000'000);
    game.confirm_next_day(1);
    game.confirm_next_day(2);
    EXPECT_EQ(game.get_status(2).energy, game.get_status(2).max_energy / 2);
}

TEST(GameTest, WakesUpInTheirBed) {
    Game game{"test", 1, test_map()};
    game.add_player(1);
    place_bed(game);
    game.move_player(1, Direction::RIGHT);  // se aleja de la cama
    end_day(game);
    EXPECT_EQ(game.get_player_zone_id(1), (ZoneId{ZoneKind::CABIN}));
    EXPECT_EQ(game.get_player_position(1).x, 6);
    EXPECT_EQ(game.get_player_position(1).y, 12);
}

TEST(GameTest, WithoutABedWakesUpAtTheDoor) {
    Game game{"test", 1, test_map()};
    game.add_player(1);
    game.move_player(1, Direction::RIGHT);
    end_day(game);
    EXPECT_EQ(game.get_player_zone_id(1), (ZoneId{ZoneKind::FARM}));
    EXPECT_EQ(game.get_player_position(1).x, SPAWN_X);
    EXPECT_EQ(game.get_player_position(1).y, SPAWN_Y);
}

// --- Mina ---
// El nivel 1 de la caverna de test_map() ya trae sus propias rocas: los tests
// miran solo la que agregan en (8, 9), al lado de donde se entra (9, 9).

namespace {

// El mapa de prueba con una roca más en (8, 9) del nivel 1.
Map map_with_a_rock() {
    Map map = test_map();
    map.cave[0].add_object({ObjectType::ORE_SPAWN, 8, 9});
    return map;
}

// Lleva al jugador de la granja al nivel 1 de la caverna, en (9, 9).
void go_to_the_cave(Game& game, PlayerId id) {
    walk(game, id, Direction::RIGHT, 9 - SPAWN_X);
    walk(game, id, Direction::DOWN, 2);  // al pueblo, en (29, 14)
    walk(game, id, Direction::LEFT, 4);  // a la caverna
}

// Si entre las rocas del nivel hay una en (x, y).
bool has_rock_at(const RocksEvent& event, int16_t x, int16_t y) {
    return std::any_of(event.rocks.begin(), event.rocks.end(),
                       [x, y](const RockInfo& rock) { return rock.pos.x == x && rock.pos.y == y; });
}

}  // namespace

// Al entrar a un nivel vacío, aparecen sus rocas.
TEST(GameTest, EnteringTheCaveFillsItWithRocks) {
    Game game("test", 1, map_with_a_rock());
    game.add_player(1);
    EXPECT_TRUE(game.get_rocks(ZoneId{ZoneKind::CAVE, 0}).rocks.empty());  // nadie entró todavía

    go_to_the_cave(game, 1);
    ASSERT_EQ(game.get_player_zone_id(1), (ZoneId{ZoneKind::CAVE, 0}));

    EXPECT_TRUE(has_rock_at(game.get_rocks(ZoneId{ZoneKind::CAVE, 0}), 8, 9));
}

// Al entrar a un nivel vacío, aparecen enemigos en sus spawns.
TEST(GameTest, EnteringTheCaveSpawnsEnemies) {
    Map map = test_map();
    // Un spawn seguro en (5, 5), salvo que el mapa ya tenga algo ahí.
    if (!map.cave[0].object_at(5, 5)) {
        map.cave[0].add_object({ObjectType::ENEMY_SPAWN, 5, 5});
    }
    Game game("test", 1, std::move(map));
    game.add_player(1);
    EXPECT_TRUE(game.get_enemies(ZoneId{ZoneKind::CAVE, 0}).enemies.empty());  // nadie entró

    go_to_the_cave(game, 1);
    ASSERT_EQ(game.get_player_zone_id(1), (ZoneId{ZoneKind::CAVE, 0}));

    const EnemiesEvent enemies = game.get_enemies(ZoneId{ZoneKind::CAVE, 0});
    ASSERT_FALSE(enemies.enemies.empty());
    EXPECT_EQ(enemies.level, 0);
    const Zone& zone = game.get_map().cave[0];
    for (const EnemyInfo& enemy: enemies.enemies) {
        EXPECT_GT(enemy.id, 0);
        EXPECT_TRUE(enemy.alive);
        EXPECT_TRUE(zone.can_walk(enemy.pos.x, enemy.pos.y));  // nada adentro de una pared
    }
}

// Un enemigo al lado le pega al jugador.
TEST(GameTest, EnemiesHurtPlayersInTheCave) {
    Game game("test", 1, test_map());
    game.add_player(1);
    go_to_the_cave(game, 1);
    const Position tile = game.get_player_position(1);
    const GameConfig config;
    // En la baldosa de la izquierda, a una de distancia (su alcance).
    game.get_mine().get_room(1).add_skeleton(Skeleton(config.skeleton,
                                                      config.skeleton_resurrection_ms,
                                                      WorldPosition{tile.x - 0.5, tile.y + 0.5}));
    const int initial_health = game.get_status(1).health;

    const MineUpdate update = game.tick_mine(10);

    EXPECT_LT(game.get_status(1).health, initial_health);
    EXPECT_EQ(update.hurt_players.count(1), 1u);
}

// La manada de orcos aparece cerca, pero nunca encima del jugador.
TEST(GameTest, OrcPackDoesNotAppearOnThePlayer) {
    Game game("test", 1, test_map());
    game.add_player(1);
    go_to_the_cave(game, 1);
    const ZoneId cave{ZoneKind::CAVE, 0};
    const Position player = game.get_player_position(1);
    const size_t before = game.get_enemies(cave).enemies.size();

    ASSERT_TRUE(game.spawn_orc_pack(cave, Position{static_cast<int16_t>(player.x - 1), player.y}));

    const EnemiesEvent after = game.get_enemies(cave);
    EXPECT_GE(after.enemies.size(), before + 3);
    for (const EnemyInfo& enemy: after.enemies) {
        EXPECT_FALSE(enemy.pos.x == player.x && enemy.pos.y == player.y);
    }
}

// El vampiro deja al jugador gravemente herido: cae sangre donde está el
// jugador y la vampira muerta de al lado revive (aunque el jugador quede desmayado).
TEST(GameTest, BloodFromAHurtPlayerRevivesTheVampire) {
    Game game("test", 1, test_map());
    game.add_player(1);
    go_to_the_cave(game, 1);
    const ZoneId cave{ZoneKind::CAVE, 0};
    const Position tile = game.get_player_position(1);
    const GameConfig config;
    MineRoom& room = game.get_mine().get_room(1);
    // La vampira a la izquierda; el vampiro arriba, a una baldosa (su alcance).
    room.add_vampire_pair(VampirePair(90, config.vampire, WorldPosition{tile.x - 0.5, tile.y + 0.5},
                                      WorldPosition{tile.x + 0.5, tile.y - 0.5}));
    std::mt19937 generator(1);
    room.hit_enemy_at(tile.x - 1, tile.y, 1000, generator);  // muere la vampira
    // Al borde de quedar gravemente herido (20% de la vida).
    const int max_health = game.get_status(1).max_health;
    game.get_player(1).set_health(max_health / 5 + 1);

    game.tick_mine(10);  // el vampiro le pega: cae sangre donde está el jugador
    const BloodEvent blood = game.get_blood(cave);
    ASSERT_FALSE(blood.stains.empty());
    EXPECT_EQ(blood.stains[0].x, tile.x);
    EXPECT_EQ(blood.stains[0].y, tile.y);

    game.tick_mine(3000);  // pasan los segundos de la resurrección
    const EnemiesEvent enemies = game.get_enemies(cave);
    const bool woman_alive = std::any_of(
            enemies.enemies.begin(), enemies.enemies.end(),
            [](const EnemyInfo& e) { return e.type == EnemyType::VAMPIRE_WOMAN && e.alive; });
    EXPECT_TRUE(woman_alive);
}
