#include <set>
#include <utility>

#include <gtest/gtest.h>

#include "client/render/map_sprites.h"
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
