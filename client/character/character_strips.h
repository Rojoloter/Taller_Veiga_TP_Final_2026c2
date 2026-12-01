#ifndef CHARACTER_STRIPS_H
#define CHARACTER_STRIPS_H

#include <array>
#include <optional>
#include <string>

#include "../../common/messages/types.h"

#include "character.h"

// Dónde están y cómo se recortan los sprites del personaje en
// assets/Characters/Generic. Lo usan la pantalla de personalización (Qt) y la
// vista del juego (SDL), para que ambas dibujen exactamente lo mismo.

// IDLE y RUN se repiten en loop; el resto son acciones con una herramienta,
// que se ven una vez.
enum class CharacterAnimation { IDLE, RUN, DIG, WATERING, MINING, ATTACK };

constexpr std::array<CharacterAnimation, 6> ALL_CHARACTER_ANIMATIONS = {
        CharacterAnimation::IDLE,     CharacterAnimation::RUN,    CharacterAnimation::DIG,
        CharacterAnimation::WATERING, CharacterAnimation::MINING, CharacterAnimation::ATTACK};

// Cantidad de frames de cada animación.
constexpr int CHARACTER_IDLE_FRAMES = 9;
constexpr int CHARACTER_RUN_FRAMES = 8;

// Cada frame de los strips mide 96x64; el personaje ocupa unos 18x21 píxeles
// en el centro. Este recorte cuadrado lo contiene en todos los frames, con
// todos los peinados y en todas las animaciones.
constexpr int CHARACTER_FRAME_WIDTH = 96;
constexpr int CHARACTER_AREA_X = 36;
constexpr int CHARACTER_AREA_Y = 16;
constexpr int CHARACTER_AREA_SIZE = 24;

// Punto del recorte donde apoya los pies (centro, abajo), para ubicar al
// personaje sobre una baldosa.
constexpr int CHARACTER_FEET_X = CHARACTER_AREA_SIZE / 2;
constexpr int CHARACTER_FEET_Y = 23;

int character_frame_count(CharacterAnimation animacion);

// Qué parte de cada frame se dibuja y dónde apoya los pies dentro de ella. En
// las acciones la herramienta sale mucho del cuerpo (la pala sube, el pico y la
// espada se estiran a los costados): el recorte es más grande. Los pies quedan
// siempre en el mismo punto del frame, así el personaje no salta al cambiar de
// animación.
struct CharacterArea {
    int x;
    int y;
    int ancho;
    int alto;
    int pies_x;  // Relativos al recorte.
    int pies_y;
};
CharacterArea character_area(CharacterAnimation animacion);

// Milisegundos que dura cada frame de una acción, y la acción entera.
int character_action_frame_ms(CharacterAnimation animacion);
int character_action_duration_ms(CharacterAnimation animacion);

// La acción que hace el personaje al usar ese objeto, o nullopt si no tiene
// (las semillas, los productos...).
std::optional<CharacterAnimation> tool_animation(ItemType objeto);

// Strip del cuerpo base y de la capa de pelo de una animación, relativos a la
// carpeta de assets. El pelado no tiene capa de pelo: devuelve "".
std::string character_body_strip(CharacterAnimation animacion);
std::string character_hair_strip(Hairstyle peinado, CharacterAnimation animacion);
// Strip de la herramienta que se dibuja encima. IDLE y RUN no tienen: devuelve "".
std::string character_tool_strip(CharacterAnimation animacion);

#endif
