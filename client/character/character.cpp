#include "character.h"

#include <algorithm>
#include <iterator>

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
    const auto it =
            std::find_if(std::begin(ALL_HAIRSTYLES), std::end(ALL_HAIRSTYLES),
                         [id](Hairstyle peinado) { return hairstyle_to_id(peinado) == id; });
    return it == std::end(ALL_HAIRSTYLES) ? Hairstyle::BALD : *it;
}
