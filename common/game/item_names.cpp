#include "item_names.h"

#include <map>

namespace {

std::string quality_name(ItemQuality calidad) {
    switch (calidad) {
        case ItemQuality::GOOD:
            return "bueno";
        case ItemQuality::EXCELLENT:
            return "excelente";
        case ItemQuality::INCREDIBLE:
            return "increíble";
        case ItemQuality::PERFECT:
            return "perfecta";
        case ItemQuality::NONE:
        case ItemQuality::BASE:  // La calidad base no tiene símbolo: no se nombra.
            break;
    }
    return "";
}

}  // namespace

std::string item_display_name(ItemType tipo) {
    static const std::map<ItemType, std::string> NOMBRES = {
            {ItemType::PICKAXE, "pico"},
            {ItemType::WATERING_CAN, "regadera"},
            {ItemType::SHOVEL, "pala"},
            {ItemType::SWORD, "espada"},
            {ItemType::STRAWBERRY, "frutilla"},
            {ItemType::GREEN_ONION, "cebolla de verdeo"},
            {ItemType::POTATO, "papa"},
            {ItemType::PUMPKIN, "calabaza"},
            {ItemType::STRAWBERRY_SEED, "semillas de frutilla"},
            {ItemType::GREEN_ONION_SEED, "semillas de cebolla de verdeo"},
            {ItemType::POTATO_SEED, "semillas de papa"},
            {ItemType::PUMPKIN_SEED, "semillas de calabaza"},
            {ItemType::COAL, "carbón"},
            {ItemType::LAPIS_LAZULI, "lapislázuli"},
            {ItemType::SILVER, "plata"},
            {ItemType::GOLD, "oro"},
            {ItemType::MILK, "leche"},
            {ItemType::EGG, "huevo"},
            {ItemType::BED, "cama"},
            {ItemType::CHEST, "cofre"},
            {ItemType::CHAIR, "silla"},
            {ItemType::TABLE, "mesa"},
            {ItemType::LAMP, "lámpara"},
            {ItemType::RUG, "alfombra"},
            {ItemType::PLANT, "planta"},
            {ItemType::BOOKCASE, "biblioteca"},
            {ItemType::PAINTING, "cuadro"},
    };
    const auto it = NOMBRES.find(tipo);
    return it == NOMBRES.end() ? "" : it->second;
}

std::string describe_items(ItemType tipo, int cantidad, ItemQuality calidad) {
    std::string texto = item_display_name(tipo);
    const std::string nombre_calidad = quality_name(calidad);
    if (!nombre_calidad.empty()) {
        texto += " (" + nombre_calidad + ")";
    }
    if (cantidad > 1) {
        texto += " x" + std::to_string(cantidad);
    }
    return texto;
}
