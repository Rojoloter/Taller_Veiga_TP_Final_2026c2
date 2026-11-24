#include "map_sprites.h"

#include <string>

namespace {

const char* const TOWN_TILES = "Misc/town.png";
const char* const DUNGEON_TILES = "Caverns/Environment/Dungeon_Tileset.png";
const char* const FARM_GROUND = "Farm/Environment/ground_01_16x16.png";
// El interior de la casa de la granja.
const char* const FARMHOUSE = "Farm/Environment/Tilesets_Farmhouse.png";
const char* const TOWN_BUILDINGS = "Market/World/StradewValley/PelicanTown_Buildings.png";

}  // namespace

SpriteRef ground_sprite_ref(GroundType tipo, ZoneKind zona) {
    if (zona == ZoneKind::CABIN) {
        if (tipo == GroundType::PATH) {
            return {FARMHOUSE, 16, 112, 16, 16};  // Piso de tablas.
        }
        if (tipo == GroundType::WALL) {
            return {FARMHOUSE, 112, 32, 16, 16};  // Pared de tablas, más clara.
        }
    }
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
        case ObjectType::CABIN_EXIT:
            break;
    }
    return std::nullopt;
}

SpriteRef tilled_soil_sprite_ref(bool regada) {
    // Baldosa suelta de surco (sin bordes que la unan a las vecinas).
    return regada ? SpriteRef{FARM_GROUND, 48, 224, 16, 16} :
                    SpriteRef{FARM_GROUND, 48, 192, 16, 16};
}

namespace {

// Grilla de 16 px con una fila por cultivo (frutilla, cebolla de verdeo, papa,
// calabaza) y sus etapas de crecimiento de izquierda a derecha.
const char* const CROPS = "Farm/Crops/Spring Crops.png";
constexpr int TAM_CULTIVO = 16;
constexpr int Y_PRIMER_CULTIVO = 16;
constexpr int ENTRE_CULTIVOS = 32;
constexpr int ETAPA_CRECIENDO = 2;  // Un brote: ya se ve que algo crece.

int crop_row(CropType cultivo) {
    switch (cultivo) {
        case CropType::STRAWBERRY:
            return 0;
        case CropType::GREEN_ONION:
            return 1;
        case CropType::POTATO:
            return 2;
        case CropType::PUMPKIN:
            return 3;
    }
    return 0;
}

// La última etapa (la planta madura): la papa tiene una más que el resto.
int last_stage(CropType cultivo) { return cultivo == CropType::POTATO ? 6 : 5; }

}  // namespace

SpriteRef crop_sprite_ref(CropType cultivo, bool listo) {
    const int etapa = listo ? last_stage(cultivo) : ETAPA_CRECIENDO;
    return {CROPS, etapa * TAM_CULTIVO, Y_PRIMER_CULTIVO + crop_row(cultivo) * ENTRE_CULTIVOS,
            TAM_CULTIVO, TAM_CULTIVO};
}

SpriteRef ready_icon_sprite_ref() { return {"Misc/expression_alerted.png", 0, 0, 0, 0}; }

SpriteRef animal_sprite_ref(AnimalKind tipo, int frame) {
    const int columna = frame % FRAMES_ANIMAL;
    if (tipo == AnimalKind::COW) {
        return {"Farm/Animals/Female Cow Brown.png", columna * 32, 0, 32, 32};  // De costado.
    }
    return {"Farm/Animals/Chicken Red.png", columna * 16, 0, 16, 16};
}

int animal_top_margin(AnimalKind tipo) { return tipo == AnimalKind::COW ? 12 : 0; }

std::optional<SpriteRef> furniture_sprite_ref(ItemType tipo) {
    // Casi todos salen de la hoja del interior de la cabaña.
    const char* const INTERIOR = "Farm/Environment/Interior.png";
    switch (tipo) {
        case ItemType::BED:
            return SpriteRef{INTERIOR, 87, 8, 18, 34};  // Parada: almohada arriba.
        case ItemType::CHEST:
            // chest.png tiene dos cofres, uno arriba del otro: se usa el de abajo.
            return SpriteRef{"Misc/chest.png", 8, 18, 15, 14};
        case ItemType::CHAIR:
            return SpriteRef{INTERIOR, 2, 125, 11, 18};
        case ItemType::TABLE:
            return SpriteRef{INTERIOR, 68, 120, 24, 23};
        case ItemType::LAMP:
            return SpriteRef{INTERIOR, 34, 0, 11, 16};
        case ItemType::RUG:
            return SpriteRef{INTERIOR, 0, 82, 48, 30};
        case ItemType::PLANT:
            return SpriteRef{INTERIOR, 4, 1, 8, 15};
        case ItemType::BOOKCASE:
            return SpriteRef{"Farm/Environment/Tilesets_Furniture.png", 80, 640, 32, 48};
        case ItemType::PAINTING:
            return SpriteRef{INTERIOR, 18, 1, 12, 15};
        default:
            return std::nullopt;
    }
}

SpriteRef mineral_rock_sprite_ref(MineralType mineral) {
    // Una fila por mineral (plata, carbón, lapislázuli, oro), cada 32 px: roca
    // grande, mediana, chica y el orbe. Se usa la mediana.
    int fila = 0;
    switch (mineral) {
        case MineralType::SILVER:
            fila = 0;
            break;
        case MineralType::COAL:
            fila = 1;
            break;
        case MineralType::LAPIS_LAZULI:
            fila = 2;
            break;
        case MineralType::GOLD:
            fila = 3;
            break;
    }
    return {"Caverns/Mining/ore.png", 37, fila * 32 + 5, 24, 22};
}

namespace {

const char* const ENEMIGOS = "Caverns/Enemies/";

// Una tira de cuadros iguales, uno al lado del otro, y el recorte alrededor
// del personaje dentro de cada cuadro (el mismo para todos, así no tiembla).
struct EnemyStrip {
    std::string archivo;
    int ancho_cuadro;
    int cuadros;
    int x;  // Recorte dentro del cuadro.
    int y;
    int ancho;
    int alto;
};

// La tira de un enemigo: atacando si tiene a un jugador en rango, quieto si
// no y está vivo, muriendo si no está vivo (atacando se ignora ahí). La
// calavera no entra acá: siempre es la de quieta (ver más abajo).
//
// El recorte se dibuja centrado en la baldosa y con su borde de abajo en el
// piso: para que el personaje no salte de lugar al pasar de una tira a otra,
// las tiras de un mismo enemigo comparten el centro y el borde de abajo (los
// pies). El de ataque es más grande, para que entre el arma.
EnemyStrip enemy_strip(EnemyType tipo, bool vivo, bool atacando) {
    const std::string base = ENEMIGOS;
    switch (tipo) {
        case EnemyType::ORC:
            // Cuadros de 100x100, el orco chiquito en el medio. El ataque levanta el
            // hacha y la revolea a la derecha: más ancho (mismo centro, x = 51) y
            // más alto (mismos pies, y = 58).
            if (!vivo) {
                return {base + "Orcs/Orc_Death.png", 100, 4, 34, 37, 34, 21};
            }
            return atacando ? EnemyStrip{base + "Orcs/Orc_Attack01.png", 100, 6, 28, 33, 46, 25} :
                              EnemyStrip{base + "Orcs/Orc_Idle.png", 100, 6, 34, 37, 34, 21};
        case EnemyType::VAMPIRE_WOMAN:
        case EnemyType::VAMPIRE_MAN:
            // El ataque se estira a la derecha y hacia arriba: las tres tiras usan el
            // ancho entero del cuadro (mismo centro), con los pies en y = 30.
            if (!vivo) {
                return {base + "Vampire/enemies-vampire_death.png", 32, 14, 0, 10, 32, 20};
            }
            return atacando ?
                           EnemyStrip{base + "Vampire/enemies-vampire_attack.png",
                                      32,
                                      16,
                                      0,
                                      4,
                                      32,
                                      26} :
                           EnemyStrip{
                                   base + "Vampire/enemies-vampire_idle.png", 32, 6, 0, 10, 32, 20};
        case EnemyType::SKELETON:
        case EnemyType::SKULL:
            break;
    }
    if (!vivo) {
        return {base + "Skeleton/V1/enemies-skeleton1_death.png", 32, 17, 2, 10, 30, 20};
    }
    return atacando ?
                   EnemyStrip{base + "Skeleton/V1/enemies-skeleton1_attack.png",
                              32,
                              9,
                              2,
                              10,
                              30,
                              20} :
                   EnemyStrip{
                           base + "Skeleton/V1/enemies-skeleton1_idle.png", 32, 6, 2, 10, 30, 20};
}

constexpr int CUADROS_CALAVERA = 4;

}  // namespace

int enemy_frame_count(EnemyType tipo, bool vivo, bool atacando) {
    if (tipo == EnemyType::SKULL) {
        return CUADROS_CALAVERA;
    }
    return vivo ? enemy_strip(tipo, vivo, atacando).cuadros : 1;  // Muerto: el cuerpo, quieto.
}

SpriteRef enemy_sprite_ref(EnemyType tipo, bool vivo, bool atacando, int frame) {
    if (tipo == EnemyType::SKULL) {
        // Un archivo por cuadro (la versión 1 tiene un recuadro rojo de depuración).
        const int cuadro = frame % CUADROS_CALAVERA + 1;
        return {std::string(ENEMIGOS) + "Skull/Idle/v2/skull_v2_" + std::to_string(cuadro) + ".png",
                0, 0, 16, 16};
    }
    const EnemyStrip tira = enemy_strip(tipo, vivo, atacando);
    const int cuadro = vivo ? frame % tira.cuadros : tira.cuadros - 1;
    return {tira.archivo, cuadro * tira.ancho_cuadro + tira.x, tira.y, tira.ancho, tira.alto};
}

SpriteRef loot_sprite_ref(int frame) {
    // Un archivo por cuadro, como la moneda del oro en el HUD.
    return {"Caverns/items and trap_animation/coin/coin_" +
                    std::to_string(frame % FRAMES_BOTIN + 1) + ".png",
            0, 0, 16, 16};
}

SpriteRef flame_sprite_ref() {
    return {std::string(ENEMIGOS) + "Skull/fire/fire_skull.png", 0, 0, 0, 0};
}

SpriteRef mine_chest_sprite_ref(bool abierto) {
    // chest_N es el cofre cerrado y chest_open_N la animación de abrirse: se
    // usa el último cuadro de cada una (quieto, y abierto del todo).
    const std::string carpeta = "Caverns/items and trap_animation/chest/";
    return {carpeta + (abierto ? "chest_open_4.png" : "chest_4.png"), 0, 0, 16, 16};
}

std::vector<BloodDrop> blood_stain_shape(const Position& baldosa) {
    // Un charco en el medio y gotas salpicadas alrededor: tres formas, elegidas
    // según la baldosa.
    static const std::vector<std::vector<BloodDrop>> FORMAS{{{4, 7, 8, 4, false},
                                                             {5, 6, 5, 6, false},
                                                             {6, 8, 4, 2, true},
                                                             {2, 4, 2, 2, false},
                                                             {13, 5, 2, 2, false},
                                                             {12, 12, 2, 1, false}},
                                                            {{5, 6, 7, 5, false},
                                                             {4, 8, 9, 2, false},
                                                             {7, 7, 3, 2, true},
                                                             {3, 12, 2, 2, false},
                                                             {13, 9, 2, 2, false},
                                                             {9, 3, 1, 2, false}},
                                                            {{3, 8, 9, 3, false},
                                                             {6, 6, 4, 6, false},
                                                             {6, 9, 3, 1, true},
                                                             {12, 4, 2, 2, false},
                                                             {2, 5, 1, 1, false},
                                                             {10, 13, 2, 1, false}}};
    const unsigned int indice = static_cast<unsigned int>(baldosa.x * 7 + baldosa.y * 13);
    return FORMAS[indice % FORMAS.size()];
}

uint8_t blood_alpha(uint32_t transcurrido_ms) {
    constexpr uint32_t DESVANECER_MS = 1000;
    constexpr int OPACA = 220;
    constexpr uint32_t EMPIEZA = DURACION_SANGRE_MS - DESVANECER_MS;
    if (transcurrido_ms <= EMPIEZA) {
        return OPACA;
    }
    if (transcurrido_ms >= DURACION_SANGRE_MS) {
        return 0;
    }
    const uint32_t falta = DURACION_SANGRE_MS - transcurrido_ms;
    return static_cast<uint8_t>(OPACA * falta / DESVANECER_MS);
}
