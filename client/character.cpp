#include "character.h"

const char* hairstyle_name(Hairstyle peinado) {
    switch (peinado) {
        case Hairstyle::BALD:
            return "Pelado";
        case Hairstyle::BOWL:
            return "Taza";
        case Hairstyle::CURLY:
            return "Rulos";
        case Hairstyle::LONG:
            return "Largo";
        case Hairstyle::MOP:
            return "Despeinado";
        case Hairstyle::SHORT:
            return "Corto";
        case Hairstyle::SPIKEY:
            return "Puntas";
    }
    return "";
}
HairstyleId hairstyle_to_id(Hairstyle peinado) { return static_cast<HairstyleId>(peinado); }

Hairstyle hairstyle_from_id(HairstyleId id) {
    for (const Hairstyle peinado: ALL_HAIRSTYLES) {
        if (hairstyle_to_id(peinado) == id) {
            return peinado;
        }
    }
    return Hairstyle::BALD;
}
