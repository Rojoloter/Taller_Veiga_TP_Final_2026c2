#include "map_sprites.h"

namespace {

const char* const TOWN_TILES = "Misc/town.png";
const char* const DUNGEON_TILES = "Caverns/Environment/Dungeon_Tileset.png";
const char* const FARM_GROUND = "Farm/Environment/ground_01_16x16.png";
const char* const TOWN_BUILDINGS = "Market/World/StradewValley/PelicanTown_Buildings.png";

}  // namespace

SpriteRef ground_sprite_ref(GroundType tipo) {
    switch (tipo) {
        case GroundType::GRASS:
            return {TOWN_TILES, 32, 32, 16, 16};
        case GroundType::DIRT:
            return {TOWN_TILES, 160, 128, 16, 16};
        case GroundType::WATER:
            return {TOWN_TILES, 192, 304, 16, 16};
        case GroundType::PATH:
            return {TOWN_TILES, 208, 256, 16, 16};
        case GroundType::STONE:
            return {DUNGEON_TILES, 96, 0, 16, 16};
        case GroundType::WALL:
            return {DUNGEON_TILES, 32, 0, 16, 16};
    }
    return {TOWN_TILES, 32, 32, 16, 16};
}

std::optional<SpriteRef> object_sprite_ref(ObjectType tipo) {
    switch (tipo) {
        case ObjectType::CABIN:
            return SpriteRef{"Farm/Environment/House.png", 144, 2, 80, 96};
        case ObjectType::MARKET:
            return SpriteRef{TOWN_BUILDINGS, 80, 176, 160, 144};
        case ObjectType::COMMUNITY_CENTER:
            return SpriteRef{TOWN_BUILDINGS, 192, 640, 192, 160};
        case ObjectType::PIERRE:
            return SpriteRef{"Market/NPCs/NPC_Pierre.png", 0, 0, 16, 32};
        case ObjectType::MARNIE:
            return SpriteRef{"Market/NPCs/NPC_Marnie.png", 0, 0, 16, 32};
        case ObjectType::CLINT:
            return SpriteRef{"Market/NPCs/NPC_Clint.png", 0, 0, 16, 32};
        case ObjectType::ROBIN:
            return SpriteRef{"Market/NPCs/NPC_Robin.png", 0, 0, 16, 32};
        case ObjectType::STAIRS:
            return SpriteRef{DUNGEON_TILES, 144, 48, 16, 16};
        case ObjectType::TREE:
            return SpriteRef{"Misc/tree1/tree1.png", 0, 0, 0, 0};
        case ObjectType::ROCK:
            return SpriteRef{"Misc/rock.png", 0, 0, 0, 0};
        case ObjectType::MINE_ENTRANCE:
            return SpriteRef{DUNGEON_TILES, 96, 48, 16, 16};
        case ObjectType::CAVE_EXIT:
            return SpriteRef{DUNGEON_TILES, 128, 48, 16, 16};
        case ObjectType::SPIKES:
            return SpriteRef{"Caverns/items and trap_animation/peaks/peaks_1.png", 0, 0, 0, 0};
        case ObjectType::FLAMETHROWER:
            return SpriteRef{"Caverns/items and trap_animation/flamethrower/flamethrower_1_1.png",
                             0, 0, 0, 0};
        case ObjectType::FARM_GATE:
        case ObjectType::TOWN_GATE:
        case ObjectType::ENEMY_SPAWN:
        case ObjectType::ORE_SPAWN:
            break;
    }
    return std::nullopt;
}

SpriteRef tilled_soil_sprite_ref(bool regada) {
    // Baldosa suelta de surco (sin bordes que la unan a las vecinas).
    return regada ? SpriteRef{FARM_GROUND, 48, 224, 16, 16} :
                    SpriteRef{FARM_GROUND, 48, 192, 16, 16};
}
