#include <set>
#include <utility>

#include <gtest/gtest.h>

#include "client/render/map_sprites.h"
#include "common/game/crop_type.h"
#include "common/game/mineral_type.h"
#include "common/map/map.h"
#include "common/messages/mine_events.h"
#include "common/messages/types.h"
#include "common/messages/world_events.h"
#include "common/resources_path.h"

namespace {

const CropType CULTIVOS[] = {CropType::STRAWBERRY, CropType::GREEN_ONION, CropType::POTATO,
                             CropType::PUMPKIN};

}  // namespace

TEST(CropSprites, EveryCropHasItsSpritesInTheAssets) {
    for (const CropType cultivo: CULTIVOS) {
        EXPECT_NO_THROW(resource(crop_sprite_ref(cultivo, false).archivo));
        EXPECT_NO_THROW(resource(crop_sprite_ref(cultivo, true).archivo));
    }
    EXPECT_NO_THROW(resource(ready_icon_sprite_ref().archivo));
}

// Creciendo y listo son dos etapas de la misma planta (misma fila).
TEST(CropSprites, ReadyIsAnotherStageOfTheSamePlant) {
    for (const CropType cultivo: CULTIVOS) {
        const SpriteRef creciendo = crop_sprite_ref(cultivo, false);
        const SpriteRef listo = crop_sprite_ref(cultivo, true);
        EXPECT_EQ(creciendo.y, listo.y);
        EXPECT_LT(creciendo.x, listo.x);
    }
}

// Cada cultivo tiene su propia fila.
TEST(CropSprites, EachCropLooksDifferent) {
    std::set<int> filas;
    for (const CropType cultivo: CULTIVOS) {
        filas.insert(crop_sprite_ref(cultivo, true).y);
    }
    EXPECT_EQ(filas.size(), 4u);
}

// Los sprites de los animales están en los assets.
TEST(CropSprites, AnimalSpritesAreInTheAssets) {
    EXPECT_NO_THROW(resource(animal_sprite_ref(AnimalKind::COW, 0).archivo));
    EXPECT_NO_THROW(resource(animal_sprite_ref(AnimalKind::CHICKEN, 0).archivo));
}

// La animación recorre los frames de la primera fila y vuelve a empezar.
TEST(CropSprites, AnimalAnimationLoops) {
    for (const AnimalKind tipo: {AnimalKind::COW, AnimalKind::CHICKEN}) {
        const SpriteRef primero = animal_sprite_ref(tipo, 0);
        EXPECT_EQ(animal_sprite_ref(tipo, 1).x, primero.ancho);
        EXPECT_EQ(animal_sprite_ref(tipo, FRAMES_ANIMAL).x, primero.x);  // Vuelve al primero.
        EXPECT_EQ(animal_sprite_ref(tipo, 3).y, 0);                      // Siempre la primera fila.
    }
}

// Dentro de la cabaña el piso y las paredes son de madera, no los del pueblo
// ni los de la mazmorra.
TEST(CropSprites, TheCabinHasItsOwnFloorAndWalls) {
    for (const GroundType tipo: {GroundType::PATH, GroundType::WALL}) {
        const SpriteRef adentro = ground_sprite_ref(tipo, ZoneKind::CABIN);
        const SpriteRef afuera = ground_sprite_ref(tipo, ZoneKind::TOWN);
        EXPECT_NE(adentro.archivo, afuera.archivo);
        EXPECT_NO_THROW(resource(adentro.archivo)) << adentro.archivo;
    }
    EXPECT_EQ(ground_sprite_ref(GroundType::WALL, ZoneKind::CAVE).archivo,
              ground_sprite_ref(GroundType::WALL, ZoneKind::TOWN).archivo);
}

// Cada mineral tiene su roca, del mismo tamaño, y está en los assets.
TEST(CropSprites, EachMineralHasItsRock) {
    std::set<std::pair<int, int>> recortes;
    for (const MineralType mineral:
         {MineralType::COAL, MineralType::LAPIS_LAZULI, MineralType::SILVER, MineralType::GOLD}) {
        const SpriteRef roca = mineral_rock_sprite_ref(mineral);
        EXPECT_NO_THROW(resource(roca.archivo)) << roca.archivo;
        EXPECT_EQ(roca.ancho, 24);
        EXPECT_EQ(roca.alto, 22);
        recortes.insert({roca.x, roca.y});
    }
    EXPECT_EQ(recortes.size(), 4u);
}

// Cada enemigo tiene sus cuadros en los assets: vivo (quieto y atacando,
// animados) y muerto, un solo cuadro.
TEST(CropSprites, EnemySpritesAreInTheAssets) {
    for (const EnemyType tipo: {EnemyType::SKELETON, EnemyType::ORC, EnemyType::VAMPIRE_WOMAN,
                                EnemyType::VAMPIRE_MAN, EnemyType::SKULL}) {
        for (const bool vivo: {true, false}) {
            for (const bool atacando: {true, false}) {
                for (int frame = 0; frame < enemy_frame_count(tipo, vivo, atacando); ++frame) {
                    const SpriteRef sprite = enemy_sprite_ref(tipo, vivo, atacando, frame);
                    EXPECT_NO_THROW(resource(sprite.archivo)) << sprite.archivo;
                    EXPECT_GT(sprite.ancho, 0);
                }
            }
        }
    }
}

// Vivo se anima en loop; muerto queda el último cuadro de su muerte.
TEST(CropSprites, EnemiesLoopAliveAndLieDead) {
    EXPECT_GT(enemy_frame_count(EnemyType::SKELETON, true, false), 1);
    EXPECT_EQ(enemy_sprite_ref(EnemyType::SKELETON, true, false, 0).x,
              enemy_sprite_ref(EnemyType::SKELETON, true, false,
                               enemy_frame_count(EnemyType::SKELETON, true, false))
                      .x);
    EXPECT_EQ(enemy_frame_count(EnemyType::ORC, false, false), 1);
    EXPECT_EQ(enemy_sprite_ref(EnemyType::ORC, false, false, 0).x,
              enemy_sprite_ref(EnemyType::ORC, false, false, 7).x);
}

// Atacando se ve distinto de parado quieto (otra tira de cuadros).
TEST(CropSprites, AttackingLooksDifferentFromIdle) {
    for (const EnemyType tipo:
         {EnemyType::SKELETON, EnemyType::ORC, EnemyType::VAMPIRE_WOMAN, EnemyType::VAMPIRE_MAN}) {
        EXPECT_NE(enemy_sprite_ref(tipo, true, true, 0).archivo,
                  enemy_sprite_ref(tipo, true, false, 0).archivo)
                << static_cast<int>(tipo);
    }
    // La calavera ataca a distancia: no tiene tira propia de ataque.
    EXPECT_EQ(enemy_sprite_ref(EnemyType::SKULL, true, true, 0).archivo,
              enemy_sprite_ref(EnemyType::SKULL, true, false, 0).archivo);
}

// El botín es una moneda que gira: sus cuadros están en los assets y dan la vuelta.
TEST(CropSprites, MineChestLooksDifferentWhenOpened) {
    EXPECT_NO_THROW(resource(mine_chest_sprite_ref(false).archivo));
    EXPECT_NO_THROW(resource(mine_chest_sprite_ref(true).archivo));
    EXPECT_NE(mine_chest_sprite_ref(false).archivo, mine_chest_sprite_ref(true).archivo);
}

// Cada gota de la mancha entra en la baldosa, y la forma no cambia entre frames.
TEST(CropSprites, BloodStainFitsItsTile) {
    for (int x = 0; x < 5; ++x) {
        const std::vector<BloodDrop> mancha =
                blood_stain_shape(Position{static_cast<int16_t>(x), 3});
        ASSERT_FALSE(mancha.empty());
        for (const BloodDrop& gota: mancha) {
            EXPECT_GE(gota.x, 0);
            EXPECT_GE(gota.y, 0);
            EXPECT_LE(gota.x + gota.ancho, 16);
            EXPECT_LE(gota.y + gota.alto, 16);
        }
        EXPECT_EQ(mancha.size(), blood_stain_shape(Position{static_cast<int16_t>(x), 3}).size());
    }
}

// Opaca hasta el último segundo, y ahí se desvanece hasta desaparecer.
TEST(CropSprites, BloodFadesWhenItDries) {
    EXPECT_EQ(blood_alpha(0), blood_alpha(DURACION_SANGRE_MS - 1000));
    EXPECT_LT(blood_alpha(DURACION_SANGRE_MS - 500), blood_alpha(0));
    EXPECT_GT(blood_alpha(DURACION_SANGRE_MS - 500), 0);
    EXPECT_EQ(blood_alpha(DURACION_SANGRE_MS), 0);
    EXPECT_EQ(blood_alpha(DURACION_SANGRE_MS * 2), 0);
}

TEST(CropSprites, LootCoinSpinsInALoop) {
    for (int frame = 0; frame < FRAMES_BOTIN; ++frame) {
        EXPECT_NO_THROW(resource(loot_sprite_ref(frame).archivo)) << frame;
    }
    EXPECT_EQ(loot_sprite_ref(0).archivo, loot_sprite_ref(FRAMES_BOTIN).archivo);
    EXPECT_NE(loot_sprite_ref(0).archivo, loot_sprite_ref(1).archivo);
}
