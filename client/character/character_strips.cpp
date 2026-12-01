#include "character_strips.h"

namespace {

// Los nombres de los archivos son <capa>_<animación>_strip<frames>.png dentro
// de una carpeta por animación.
std::string strip_path(CharacterAnimation animacion, const std::string& capa) {
    const char* carpeta = "IDLE";
    const char* nombre = "idle";
    switch (animacion) {
        case CharacterAnimation::IDLE:
            break;
        case CharacterAnimation::RUN:
            carpeta = "RUN";
            nombre = "run";
            break;
        case CharacterAnimation::DIG:
            carpeta = "DIG";
            nombre = "dig";
            break;
        case CharacterAnimation::WATERING:
            carpeta = "WATERING";
            nombre = "watering";
            break;
        case CharacterAnimation::MINING:
            carpeta = "MINING";
            nombre = "mining";
            break;
        case CharacterAnimation::ATTACK:
            carpeta = "ATTACK_WITH_SWORD";
            nombre = "attack";
            break;
    }
    return std::string("Characters/Generic/") + carpeta + "/" + capa + "_" + nombre + "_strip" +
           std::to_string(character_frame_count(animacion)) + ".png";
}

// Recorte de las acciones (ver CharacterArea): contiene la herramienta en
// todos los frames de las cuatro, con los pies en el mismo punto del frame que
// en IDLE y RUN (x = 48, y = 39).
constexpr CharacterArea AREA_ACCION{24, 8, 68, 37, 24, 31};

}  // namespace

int character_frame_count(CharacterAnimation animacion) {
    switch (animacion) {
        case CharacterAnimation::IDLE:
            return CHARACTER_IDLE_FRAMES;
        case CharacterAnimation::RUN:
            return CHARACTER_RUN_FRAMES;
        case CharacterAnimation::DIG:
            return 13;
        case CharacterAnimation::WATERING:
            return 5;
        case CharacterAnimation::MINING:
        case CharacterAnimation::ATTACK:
            return 10;
    }
    return CHARACTER_IDLE_FRAMES;
}

CharacterArea character_area(CharacterAnimation animacion) {
    if (animacion == CharacterAnimation::IDLE || animacion == CharacterAnimation::RUN) {
        return {CHARACTER_AREA_X,    CHARACTER_AREA_Y, CHARACTER_AREA_SIZE,
                CHARACTER_AREA_SIZE, CHARACTER_FEET_X, CHARACTER_FEET_Y};
    }
    return AREA_ACCION;
}

int character_action_frame_ms(CharacterAnimation animacion) {
    switch (animacion) {
        case CharacterAnimation::DIG:
            return 45;
        case CharacterAnimation::WATERING:
            return 110;
        case CharacterAnimation::MINING:
            return 60;
        case CharacterAnimation::ATTACK:
            return 45;
        case CharacterAnimation::IDLE:
        case CharacterAnimation::RUN:
            break;
    }
    return 100;
}

int character_action_duration_ms(CharacterAnimation animacion) {
    return character_frame_count(animacion) * character_action_frame_ms(animacion);
}

std::optional<CharacterAnimation> tool_animation(ItemType objeto) {
    switch (objeto) {
        case ItemType::SHOVEL:
            return CharacterAnimation::DIG;
        case ItemType::WATERING_CAN:
            return CharacterAnimation::WATERING;
        case ItemType::PICKAXE:
            return CharacterAnimation::MINING;
        case ItemType::SWORD:
            return CharacterAnimation::ATTACK;
        default:
            return std::nullopt;
    }
}

std::string character_tool_strip(CharacterAnimation animacion) {
    if (animacion == CharacterAnimation::IDLE || animacion == CharacterAnimation::RUN) {
        return "";
    }
    return strip_path(animacion, "tools");
}

std::string character_body_strip(CharacterAnimation animacion) {
    return strip_path(animacion, "base");
}

std::string character_hair_strip(Hairstyle peinado, CharacterAnimation animacion) {
    switch (peinado) {
        case Hairstyle::BOWL:
            return strip_path(animacion, "bowlhair");
        case Hairstyle::CURLY:
            return strip_path(animacion, "curlyhair");
        case Hairstyle::LONG:
            return strip_path(animacion, "longhair");
        case Hairstyle::MOP:
            return strip_path(animacion, "mophair");
        case Hairstyle::SHORT:
            return strip_path(animacion, "shorthair");
        case Hairstyle::SPIKEY:
            return strip_path(animacion, "spikeyhair");
        case Hairstyle::BALD:
            break;
    }
    return "";  // El pelado no tiene capa de pelo.
}
