#include "client/hud/item_sprites.h"

#include <iterator>
#include <set>
#include <string>
#include <utility>

#include <gtest/gtest.h>

#include "client/render/map_sprites.h"
#include "common/game/furniture_rules.h"
#include "common/messages/types.h"
#include "common/resources_path.h"

namespace {

// Todos los objetos que tienen que tener ícono (todos menos NONE y la regadera,
// que se dibuja a mano). Si se agrega un ItemType, va acá y en item_sprites.
const ItemType CON_ICONO[] = {
        ItemType::PICKAXE,
        ItemType::SHOVEL,
        ItemType::SWORD,
        ItemType::STRAWBERRY,
        ItemType::GREEN_ONION,
        ItemType::POTATO,
        ItemType::PUMPKIN,
        ItemType::STRAWBERRY_SEED,
        ItemType::GREEN_ONION_SEED,
        ItemType::POTATO_SEED,
        ItemType::PUMPKIN_SEED,
        ItemType::COAL,
        ItemType::LAPIS_LAZULI,
        ItemType::SILVER,
        ItemType::GOLD,
        ItemType::MILK,
        ItemType::EGG,
        ItemType::BED,
        ItemType::CHEST,
        ItemType::CHAIR,
        ItemType::TABLE,
        ItemType::LAMP,
        ItemType::RUG,
        ItemType::PLANT,
        ItemType::BOOKCASE,
        ItemType::PAINTING,
};

// El último valor de ItemType: si se agrega uno al final, este test avisa.
constexpr ItemType ULTIMO_ITEM = ItemType::PAINTING;

}  // namespace

TEST(ItemSprites, EveryItemHasAnIconInTheAssets) {
    for (const ItemType tipo: CON_ICONO) {
        const auto sprite = item_sprite_ref(tipo, ItemQuality::NONE);
        ASSERT_TRUE(sprite.has_value()) << static_cast<int>(tipo);
        EXPECT_NO_THROW(resource(sprite->archivo)) << sprite->archivo;
    }
}

TEST(ItemSprites, NoItemWasLeftOut) {
    // Cada ItemType es NONE, la regadera, o está en CON_ICONO.
    const std::set<ItemType> listados(std::begin(CON_ICONO), std::end(CON_ICONO));
    EXPECT_EQ(listados.size() + 2, static_cast<size_t>(ULTIMO_ITEM) + 1);
}

TEST(ItemSprites, NothingToDrawForEmptySlotsAndTheWateringCan) {
    EXPECT_FALSE(item_sprite_ref(ItemType::NONE, ItemQuality::NONE).has_value());
    EXPECT_FALSE(item_sprite_ref(ItemType::WATERING_CAN, ItemQuality::NONE).has_value());
}

// Cada calidad con símbolo usa su propio ícono; la base, el producto sin símbolo.
TEST(ItemSprites, CropsHaveOneIconPerQuality) {
    const auto sin_calidad = item_sprite_ref(ItemType::POTATO, ItemQuality::NONE);
    const auto base = item_sprite_ref(ItemType::POTATO, ItemQuality::BASE);
    EXPECT_EQ(base->x, sin_calidad->x);

    std::set<std::pair<int, int>> recortes{{base->x, base->y}};
    for (const ItemQuality calidad: {ItemQuality::GOOD, ItemQuality::EXCELLENT,
                                     ItemQuality::INCREDIBLE, ItemQuality::PERFECT}) {
        const auto sprite = item_sprite_ref(ItemType::POTATO, calidad);
        EXPECT_EQ(sprite->y, base->y);  // Misma fila: es la misma papa.
        recortes.insert({sprite->x, sprite->y});
    }
    EXPECT_EQ(recortes.size(), 5u);
}

// La semilla y el producto de un mismo cultivo son íconos distintos.
TEST(ItemSprites, SeedsAreNotTheProduct) {
    const auto semilla = item_sprite_ref(ItemType::PUMPKIN_SEED, ItemQuality::NONE);
    const auto calabaza = item_sprite_ref(ItemType::PUMPKIN, ItemQuality::NONE);
    EXPECT_EQ(semilla->y, calabaza->y);
    EXPECT_NE(semilla->x, calabaza->x);
}

// Los muebles tienen dibujo para la granja, y su ícono es ese mismo dibujo.
TEST(ItemSprites, FurnitureIconIsItsSpriteOnTheFarm) {
    for (const ItemType tipo: CON_ICONO) {
        const auto en_la_granja = furniture_sprite_ref(tipo);
        ASSERT_EQ(en_la_granja.has_value(), is_furniture(tipo)) << static_cast<int>(tipo);
        if (en_la_granja) {
            const auto icono = item_sprite_ref(tipo, ItemQuality::NONE);
            EXPECT_EQ(icono->archivo, en_la_granja->archivo);
            EXPECT_EQ(icono->x, en_la_granja->x);
            EXPECT_EQ(icono->y, en_la_granja->y);
        }
    }
}
