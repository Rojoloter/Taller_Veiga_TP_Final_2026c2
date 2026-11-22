#include "item_sprites.h"

namespace {

// Grilla de 16 px: una fila por cultivo (frutilla, cebolla de verdeo, papa,
// calabaza), con sus etapas de crecimiento, el sobre de semillas, el producto y
// el producto con cada símbolo de calidad.
const char* const CROPS = "Farm/Crops/Spring Crops.png";
constexpr int TAM_CULTIVO = 16;
constexpr int Y_PRIMER_CULTIVO = 16;
constexpr int ENTRE_CULTIVOS = 32;
constexpr int X_SEMILLA = 112;
constexpr int X_PRODUCTO = 128;
constexpr int X_PRIMERA_CALIDAD = 144;  // GOOD; siguen EXCELLENT, INCREDIBLE, PERFECT

// Una fila por mineral, que termina en el orbe: plata, carbón, lapislázuli, oro.
const char* const ORES = "Caverns/Mining/ore.png";
constexpr int X_ORBE = 100;
constexpr int Y_PRIMER_ORBE = 17;
constexpr int ENTRE_ORBES = 32;
constexpr int TAM_ORBE = 10;

// Fila del cultivo dentro de CROPS.
enum class Crop { STRAWBERRY = 0, GREEN_ONION = 1, POTATO = 2, PUMPKIN = 3 };
// Fila del mineral dentro de ORES.
enum class Ore { SILVER = 0, COAL = 1, LAPIS_LAZULI = 2, GOLD = 3 };

int crop_y(Crop cultivo) { return Y_PRIMER_CULTIVO + static_cast<int>(cultivo) * ENTRE_CULTIVOS; }

SpriteRef seed(Crop cultivo) {
    return {CROPS, X_SEMILLA, crop_y(cultivo), TAM_CULTIVO, TAM_CULTIVO};
}

SpriteRef product(Crop cultivo, ItemQuality calidad) {
    int x = X_PRODUCTO;
    switch (calidad) {
        case ItemQuality::GOOD:
        case ItemQuality::EXCELLENT:
        case ItemQuality::INCREDIBLE:
        case ItemQuality::PERFECT:
            x = X_PRIMERA_CALIDAD +
                (static_cast<int>(calidad) - static_cast<int>(ItemQuality::GOOD)) * TAM_CULTIVO;
            break;
        case ItemQuality::NONE:
        case ItemQuality::BASE:  // La calidad base no tiene símbolo.
            break;
    }
    return {CROPS, x, crop_y(cultivo), TAM_CULTIVO, TAM_CULTIVO};
}

SpriteRef orb(Ore mineral) {
    return {ORES, X_ORBE, Y_PRIMER_ORBE + static_cast<int>(mineral) * ENTRE_ORBES, TAM_ORBE,
            TAM_ORBE};
}

}  // namespace

std::optional<SpriteRef> item_sprite_ref(ItemType tipo, ItemQuality calidad) {
    switch (tipo) {
        case ItemType::PICKAXE:
            return SpriteRef{"Misc/pickaxe.png", 0, 0, 0, 0};
        case ItemType::SHOVEL:
            return SpriteRef{"Misc/shovel.png", 0, 0, 0, 0};
        case ItemType::SWORD:
            return SpriteRef{"Misc/sword.png", 0, 0, 0, 0};

        case ItemType::STRAWBERRY:
            return product(Crop::STRAWBERRY, calidad);
        case ItemType::GREEN_ONION:
            return product(Crop::GREEN_ONION, calidad);
        case ItemType::POTATO:
            return product(Crop::POTATO, calidad);
        case ItemType::PUMPKIN:
            return product(Crop::PUMPKIN, calidad);

        case ItemType::STRAWBERRY_SEED:
            return seed(Crop::STRAWBERRY);
        case ItemType::GREEN_ONION_SEED:
            return seed(Crop::GREEN_ONION);
        case ItemType::POTATO_SEED:
            return seed(Crop::POTATO);
        case ItemType::PUMPKIN_SEED:
            return seed(Crop::PUMPKIN);

        case ItemType::COAL:
            return orb(Ore::COAL);
        case ItemType::LAPIS_LAZULI:
            return orb(Ore::LAPIS_LAZULI);
        case ItemType::SILVER:
            return orb(Ore::SILVER);
        case ItemType::GOLD:
            return orb(Ore::GOLD);

        case ItemType::MILK:
            return SpriteRef{"Farm/Animals/milk.png", 0, 0, 0, 0};
        case ItemType::EGG:
            return SpriteRef{"Farm/Animals/egg.png", 0, 0, 0, 0};
        case ItemType::BED:
            return SpriteRef{"Farm/Environment/Interior.png", 87, 8, 18, 34};
        case ItemType::CHEST:
            // La imagen tiene margen transparente: se recorta solo el cofre.
            return SpriteRef{"Misc/chest.png", 8, 3, 15, 29};

        case ItemType::WATERING_CAN:  // No hay sprite: GameView la dibuja a mano.
        case ItemType::NONE:
        case ItemType::CHAIR:  // TODO: Falta agregar estos sprites
        case ItemType::TABLE:
        case ItemType::LAMP:
        case ItemType::RUG:
        case ItemType::PLANT:
        case ItemType::BOOKCASE:
        case ItemType::PAINTING:
            return std::nullopt;
    }
    return std::nullopt;
}
