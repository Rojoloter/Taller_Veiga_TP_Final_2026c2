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
    }
    return std::string("Characters/Generic/") + carpeta + "/" + capa + "_" + nombre + "_strip" +
           std::to_string(character_frame_count(animacion)) + ".png";
}

}  // namespace

int character_frame_count(CharacterAnimation animacion) {
    return animacion == CharacterAnimation::RUN ? CHARACTER_RUN_FRAMES : CHARACTER_IDLE_FRAMES;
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
