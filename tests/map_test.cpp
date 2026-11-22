#include "../common/map.h"

#include <stdexcept>
#include <vector>

#include <gtest/gtest.h>

namespace {

// Un mapa mínimo que cumple todas las reglas de validate().
Map valid_map() {
    Map map{"Mundo", Zone(ZoneKind::FARM, 10, 10), Zone(ZoneKind::TOWN, 30, 15), {}};
    map.farm.add_object({ObjectType::CABIN, 1, 1});  // 5x6
    map.farm.add_object({ObjectType::FARM_GATE, 9, 9});
    map.town.add_object({ObjectType::MARKET, 0, 0});             // 10x9
    map.town.add_object({ObjectType::COMMUNITY_CENTER, 11, 0});  // 12x10
    map.town.add_object({ObjectType::PIERRE, 0, 11});            // 1x2
    map.town.add_object({ObjectType::MARNIE, 1, 11});
    map.town.add_object({ObjectType::CLINT, 2, 11});
    map.town.add_object({ObjectType::ROBIN, 3, 11});
    map.town.add_object({ObjectType::TOWN_GATE, 29, 14});
    map.town.add_object({ObjectType::MINE_ENTRANCE, 25, 14});
    for (size_t i = 0; i < CAVE_LEVELS; ++i) {
        Zone level(ZoneKind::CAVE, 10, 10);
        if (i + 1 < CAVE_LEVELS) {
            level.add_object({ObjectType::STAIRS, 0, 0});  // el último nivel no tiene
        }
        level.add_object({ObjectType::CAVE_EXIT, 9, 9});
        level.add_object({ObjectType::ENEMY_SPAWN, 5, 5});
        level.add_object({ObjectType::ORE_SPAWN, 3, 3});
        map.cave.push_back(level);
    }
    return map;
}

}  // namespace

// --- Suelo ---

TEST(ZoneTest, StartsAsGrassWithNoObjects) {
    Zone zone(ZoneKind::FARM, 4, 3);
    EXPECT_EQ(zone.get_kind(), ZoneKind::FARM);
    EXPECT_EQ(zone.get_width(), 4);
    EXPECT_EQ(zone.get_height(), 3);
    EXPECT_EQ(zone.get_ground(3, 2), GroundType::GRASS);
    EXPECT_TRUE(zone.get_objects().empty());
}

TEST(ZoneTest, CaveStartsAsStone) {
    Zone cave(ZoneKind::CAVE, 3, 3);
    EXPECT_EQ(cave.get_ground(1, 1), GroundType::STONE);
}

TEST(ZoneTest, SetGroundChangesOnlyThatTile) {
    Zone zone(ZoneKind::FARM, 4, 3);
    zone.set_ground(2, 1, GroundType::WATER);
    EXPECT_EQ(zone.get_ground(2, 1), GroundType::WATER);
    EXPECT_EQ(zone.get_ground(1, 2), GroundType::GRASS);  // (x, y) no se confunden
}

TEST(ZoneTest, GroundOutOfBoundsThrows) {
    Zone zone(ZoneKind::FARM, 4, 3);
    EXPECT_THROW(zone.get_ground(4, 0), std::out_of_range);
    EXPECT_THROW(zone.set_ground(-1, 0, GroundType::DIRT), std::out_of_range);
}

TEST(ZoneTest, FillPaintsEveryTileAndKeepsObjects) {
    Zone zone(ZoneKind::FARM, 4, 3);
    zone.add_object({ObjectType::ROCK, 1, 1});
    zone.fill(GroundType::PATH);
    EXPECT_EQ(zone.get_ground(0, 0), GroundType::PATH);
    EXPECT_EQ(zone.get_ground(3, 2), GroundType::PATH);
    EXPECT_EQ(zone.count(ObjectType::ROCK), 1u);
}

// --- Tamaño ---

TEST(ZoneTest, ResizeKeepsGroundAndFillsWithDefault) {
    Zone zone(ZoneKind::FARM, 4, 3);
    zone.set_ground(3, 2, GroundType::WATER);
    zone.resize(6, 5);
    EXPECT_EQ(zone.get_width(), 6);
    EXPECT_EQ(zone.get_height(), 5);
    EXPECT_EQ(zone.get_ground(3, 2), GroundType::WATER);  // se conservó
    EXPECT_EQ(zone.get_ground(5, 4), GroundType::GRASS);  // lo nuevo es el suelo por defecto
}

TEST(ZoneTest, ResizeFillsCaveWithStone) {
    Zone cave(ZoneKind::CAVE, 2, 2);
    cave.resize(4, 4);
    EXPECT_EQ(cave.get_ground(3, 3), GroundType::STONE);
}

TEST(ZoneTest, ResizeCannotCutObjects) {
    Zone zone(ZoneKind::FARM, 10, 10);
    zone.add_object({ObjectType::ROCK, 8, 8});
    EXPECT_THROW(zone.resize(8, 8), std::invalid_argument);
    EXPECT_EQ(zone.get_width(), 10);  // no cambió nada
}

// --- Objetos ---

TEST(ZoneTest, AddAndRemoveObject) {
    Zone zone(ZoneKind::FARM, 4, 3);
    zone.add_object({ObjectType::ROCK, 1, 1});
    EXPECT_EQ(zone.count(ObjectType::ROCK), 1u);

    zone.remove_object(1, 1);
    EXPECT_EQ(zone.count(ObjectType::ROCK), 0u);
}

TEST(ZoneTest, CannotAddTwoObjectsOnSameTile) {
    Zone zone(ZoneKind::FARM, 4, 3);
    zone.add_object({ObjectType::ROCK, 1, 1});
    EXPECT_THROW(zone.add_object({ObjectType::ROCK, 1, 1}), std::invalid_argument);
}

TEST(ZoneTest, CannotAddObjectOutOfBounds) {
    Zone zone(ZoneKind::FARM, 4, 3);
    EXPECT_THROW(zone.add_object({ObjectType::ROCK, 0, 3}), std::out_of_range);
}

TEST(ZoneTest, BigObjectMustFitEntirely) {
    Zone zone(ZoneKind::FARM, 8, 8);
    // La cabaña (5x6) empieza adentro pero se sale por la derecha.
    EXPECT_THROW(zone.add_object({ObjectType::CABIN, 4, 0}), std::out_of_range);
    EXPECT_NO_THROW(zone.add_object({ObjectType::CABIN, 3, 0}));
}

TEST(ZoneTest, BigObjectsCannotOverlap) {
    Zone zone(ZoneKind::FARM, 10, 10);
    zone.add_object({ObjectType::CABIN, 0, 0});  // ocupa x 0..4, y 0..5
    EXPECT_THROW(zone.add_object({ObjectType::TREE, 4, 5}), std::invalid_argument);
    EXPECT_NO_THROW(zone.add_object({ObjectType::TREE, 5, 0}));  // justo al lado
}

TEST(ZoneTest, RemoveFromAnyTileOfTheObject) {
    Zone zone(ZoneKind::FARM, 10, 10);
    zone.add_object({ObjectType::CABIN, 0, 0});
    zone.remove_object(3, 2);  // no es la esquina, pero es parte de la cabaña
    EXPECT_EQ(zone.count(ObjectType::CABIN), 0u);
}

TEST(ZoneTest, ObjectAtFindsTheObjectCoveringTheTile) {
    Zone zone(ZoneKind::FARM, 10, 10);
    zone.add_object({ObjectType::CABIN, 2, 2});
    ASSERT_TRUE(zone.object_at(4, 3).has_value());
    EXPECT_EQ(zone.object_at(4, 3)->type, ObjectType::CABIN);
    EXPECT_FALSE(zone.object_at(0, 0).has_value());
}

TEST(ZoneTest, ObjectNotAllowedInZoneThrows) {
    Zone farm(ZoneKind::FARM, 10, 10);
    Zone cave(ZoneKind::CAVE, 10, 10);
    EXPECT_THROW(farm.add_object({ObjectType::PIERRE, 0, 0}), std::invalid_argument);
    EXPECT_THROW(cave.add_object({ObjectType::TREE, 0, 0}), std::invalid_argument);
}

TEST(ZoneTest, MaxCountIsEnforced) {
    Zone farm(ZoneKind::FARM, 20, 20);
    farm.add_object({ObjectType::CABIN, 0, 0});
    EXPECT_THROW(farm.add_object({ObjectType::CABIN, 10, 10}), std::invalid_argument);
    // Los decorativos no tienen límite.
    farm.add_object({ObjectType::ROCK, 10, 10});
    EXPECT_NO_THROW(farm.add_object({ObjectType::ROCK, 12, 12}));
}

// --- Paredes y trampas ---

TEST(ZoneTest, FlamethrowerOnlyOnWall) {
    Zone cave(ZoneKind::CAVE, 5, 5);
    cave.set_ground(0, 0, GroundType::WALL);
    EXPECT_THROW(cave.add_object({ObjectType::FLAMETHROWER, 1, 1}), std::invalid_argument);
    EXPECT_NO_THROW(cave.add_object({ObjectType::FLAMETHROWER, 0, 0}));
}

TEST(ZoneTest, OtherObjectsNotOnWall) {
    Zone cave(ZoneKind::CAVE, 5, 5);
    cave.set_ground(0, 0, GroundType::WALL);
    EXPECT_THROW(cave.add_object({ObjectType::SPIKES, 0, 0}), std::invalid_argument);
    EXPECT_THROW(cave.add_object({ObjectType::STAIRS, 0, 0}), std::invalid_argument);
    EXPECT_THROW(cave.add_object({ObjectType::ENEMY_SPAWN, 0, 0}), std::invalid_argument);
    EXPECT_NO_THROW(cave.add_object({ObjectType::SPIKES, 1, 1}));
}

TEST(ZoneTest, TrapsOnlyInCaveAndUnlimited) {
    Zone farm(ZoneKind::FARM, 5, 5);
    Zone cave(ZoneKind::CAVE, 5, 5);
    EXPECT_THROW(farm.add_object({ObjectType::SPIKES, 0, 0}), std::invalid_argument);
    cave.add_object({ObjectType::SPIKES, 0, 0});
    EXPECT_NO_THROW(cave.add_object({ObjectType::SPIKES, 1, 0}));
}

// --- Spawns ---

TEST(ZoneTest, SpawnsOnlyInCaveAndUnlimited) {
    Zone farm(ZoneKind::FARM, 5, 5);
    Zone cave(ZoneKind::CAVE, 5, 5);
    EXPECT_THROW(farm.add_object({ObjectType::ENEMY_SPAWN, 0, 0}), std::invalid_argument);
    EXPECT_THROW(farm.add_object({ObjectType::ORE_SPAWN, 0, 0}), std::invalid_argument);
    cave.add_object({ObjectType::ENEMY_SPAWN, 0, 0});
    EXPECT_NO_THROW(cave.add_object({ObjectType::ENEMY_SPAWN, 1, 0}));
    EXPECT_NO_THROW(cave.add_object({ObjectType::ORE_SPAWN, 2, 0}));
    EXPECT_NO_THROW(cave.add_object({ObjectType::ORE_SPAWN, 3, 0}));
}

// --- Cabaña ---

// El interior lo arma el server: paredes alrededor, piso adentro y la salida
// en el medio de la fila de abajo.
TEST(ZoneTest, CabinInteriorHasWallsAndAnExit) {
    const Zone cabin = cabin_interior(15, 15);
    EXPECT_EQ(cabin.get_kind(), ZoneKind::CABIN);
    EXPECT_FALSE(cabin.can_walk(0, 0));    // pared
    EXPECT_FALSE(cabin.can_walk(14, 7));   // pared
    EXPECT_TRUE(cabin.can_walk(7, 7));     // piso
    EXPECT_EQ(cabin.count(ObjectType::CABIN_EXIT), 1u);
    EXPECT_TRUE(cabin.can_walk(7, 14));    // la salida se pisa
}

// Todo mapa trae su cabaña, aunque el editor no la arme.
TEST(ZoneTest, EveryMapHasACabin) {
    const Map map = valid_map();
    EXPECT_EQ(get_zone(map, ZoneId{ZoneKind::CABIN}).get_kind(), ZoneKind::CABIN);
}

TEST(ZoneTest, CabinExitOnlyInTheCabin) {
    Zone farm(ZoneKind::FARM, 5, 5);
    EXPECT_THROW(farm.add_object({ObjectType::CABIN_EXIT, 0, 0}), std::invalid_argument);
}

// --- Validación ---

TEST(ValidateTest, ValidMapHasNoErrors) { EXPECT_TRUE(validate(valid_map()).empty()); }

TEST(ValidateTest, MissingCabin) {
    Map map = valid_map();
    map.farm.remove_object(2, 2);
    EXPECT_EQ(validate(map).size(), 1u);
}

TEST(ValidateTest, MissingMerchant) {
    Map map = valid_map();
    map.town.remove_object(0, 12);  // la parte de abajo de Pierre
    EXPECT_EQ(validate(map).size(), 1u);
}

TEST(ValidateTest, CaveWithoutLevels) {
    Map map = valid_map();
    map.cave.clear();
    EXPECT_EQ(validate(map).size(), 1u);  // solo "tienen que ser 10"
}

TEST(ValidateTest, CaveWithWrongNumberOfLevels) {
    Map map = valid_map();
    map.cave.pop_back();  // 9 niveles: el 9 ahora es el último, pero igual necesita escalera
    EXPECT_EQ(validate(map).size(), 1u);
}

TEST(ValidateTest, LevelWithoutStairs) {
    Map map = valid_map();
    map.cave[0].remove_object(0, 0);
    EXPECT_EQ(validate(map).size(), 1u);
}

TEST(ValidateTest, LastLevelDoesNotNeedStairs) {
    const Map map = valid_map();
    EXPECT_EQ(map.cave.back().count(ObjectType::STAIRS), 0u);
    EXPECT_TRUE(validate(map).empty());
}

TEST(ValidateTest, LevelWithoutExit) {
    Map map = valid_map();
    map.cave[4].remove_object(9, 9);
    EXPECT_EQ(validate(map).size(), 1u);
}

TEST(ValidateTest, LevelWithoutEnemySpawn) {
    Map map = valid_map();
    map.cave[3].remove_object(5, 5);
    EXPECT_EQ(validate(map).size(), 1u);
}

TEST(ValidateTest, LevelWithoutOreSpawn) {
    Map map = valid_map();
    map.cave[3].remove_object(3, 3);
    EXPECT_EQ(validate(map).size(), 1u);
}

TEST(ValidateTest, ReportsAllErrorsTogether) {
    Map map{"", Zone(ZoneKind::FARM, 10, 10), Zone(ZoneKind::TOWN, 10, 10), {}};
    // nombre + 2 de la granja + 8 del pueblo + cantidad de niveles
    // (sin niveles no hay reglas por nivel)
    EXPECT_EQ(validate(map).size(), 12u);
}

TEST(ValidateTest, CheckMapListsEveryRule) {
    const std::vector<ValidationCheck> checks = check_map(valid_map());
    // nombre + 2 granja + 8 pueblo + cantidad de niveles + 9 escaleras + 10 salidas
    // + 10 spawns de enemigos + 10 spawns de minerales
    EXPECT_EQ(checks.size(), 51u);
    for (const ValidationCheck& check: checks) {
        EXPECT_TRUE(check.ok()) << check.label;
    }
}

// --- Movimiento ---

TEST(ZoneTest, CanWalkOnWalkableGround) {
    Zone zone(ZoneKind::FARM, 5, 5);
    zone.set_ground(1, 0, GroundType::PATH);
    zone.set_ground(2, 0, GroundType::WATER);
    EXPECT_TRUE(zone.can_walk(0, 0));   // pasto
    EXPECT_TRUE(zone.can_walk(1, 0));   // camino
    EXPECT_FALSE(zone.can_walk(2, 0));  // agua
}

TEST(ZoneTest, CannotWalkOnWallsOrOutside) {
    Zone cave(ZoneKind::CAVE, 5, 5);
    cave.set_ground(0, 0, GroundType::WALL);
    EXPECT_FALSE(cave.can_walk(0, 0));
    EXPECT_FALSE(cave.can_walk(-1, 0));
    EXPECT_FALSE(cave.can_walk(5, 0));
}

TEST(ZoneTest, BigObjectsBlockEveryTile) {
    Zone zone(ZoneKind::FARM, 10, 10);
    zone.add_object({ObjectType::CABIN, 0, 0});  // 5x6
    EXPECT_FALSE(zone.can_walk(0, 0));
    EXPECT_FALSE(zone.can_walk(4, 5));  // la otra esquina
    EXPECT_TRUE(zone.can_walk(5, 0));   // al lado
}

TEST(ZoneTest, ExitsTrapsAndSpawnsCanBeStepped) {
    Zone cave(ZoneKind::CAVE, 5, 5);
    cave.add_object({ObjectType::STAIRS, 0, 0});
    cave.add_object({ObjectType::CAVE_EXIT, 1, 0});
    cave.add_object({ObjectType::SPIKES, 2, 0});
    cave.add_object({ObjectType::ENEMY_SPAWN, 3, 0});
    EXPECT_TRUE(cave.can_walk(0, 0));
    EXPECT_TRUE(cave.can_walk(1, 0));
    EXPECT_TRUE(cave.can_walk(2, 0));
    EXPECT_TRUE(cave.can_walk(3, 0));
}

// --- Cultivo ---

TEST(ZoneTest, CanTillGrassAndDirtInTheFarm) {
    Zone farm(ZoneKind::FARM, 5, 5);
    farm.set_ground(1, 0, GroundType::DIRT);
    EXPECT_TRUE(can_till(farm, 0, 0));  // pasto
    EXPECT_TRUE(can_till(farm, 1, 0));  // tierra
}

TEST(ZoneTest, CannotTillOtherGroundsOrObjects) {
    Zone farm(ZoneKind::FARM, 5, 5);
    farm.set_ground(0, 0, GroundType::PATH);
    farm.set_ground(1, 0, GroundType::WATER);
    farm.add_object({ObjectType::ROCK, 2, 0});
    farm.add_object({ObjectType::FARM_GATE, 3, 0});  // se pisa, pero no se ara
    EXPECT_FALSE(can_till(farm, 0, 0));
    EXPECT_FALSE(can_till(farm, 1, 0));
    EXPECT_FALSE(can_till(farm, 2, 0));
    EXPECT_FALSE(can_till(farm, 3, 0));
    EXPECT_FALSE(can_till(farm, 5, 0));  // afuera
}

TEST(ZoneTest, CannotTillOutsideTheFarm) {
    Zone town(ZoneKind::TOWN, 5, 5);
    EXPECT_FALSE(can_till(town, 0, 0));
}
