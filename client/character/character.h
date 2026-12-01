#ifndef CHARACTER_H
#define CHARACTER_H

#include <array>
#include <string>

#include "../../common/messages/types.h"
// Peinados disponibles en los sprites de assets/Characters/Generic. BALD es
// el cuerpo base, sin capa de pelo.
enum class Hairstyle { BALD, BOWL, CURLY, LONG, MOP, SHORT, SPIKEY };

// Todos los peinados, en el orden en que se recorren en la personalización.
constexpr std::array<Hairstyle, 7> ALL_HAIRSTYLES = {
        Hairstyle::BALD, Hairstyle::BOWL,  Hairstyle::CURLY,  Hairstyle::LONG,
        Hairstyle::MOP,  Hairstyle::SHORT, Hairstyle::SPIKEY,
};

// Personaje elegido en la pantalla de personalización.
struct Character {
    std::string nombre;
    Hairstyle peinado;
};

// Nombre del peinado para mostrar en la interfaz.
const char* hairstyle_name(Hairstyle peinado);
HairstyleId hairstyle_to_id(Hairstyle peinado);
Hairstyle hairstyle_from_id(HairstyleId id);
#endif
