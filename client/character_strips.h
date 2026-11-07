#ifndef CHARACTER_STRIPS_H
#define CHARACTER_STRIPS_H

#include <array>
#include <string>

#include "character.h"

// Dónde están y cómo se recortan los sprites del personaje en
// assets/Characters/Generic. Lo usan la pantalla de personalización (Qt) y la
// vista del juego (SDL), para que ambas dibujen exactamente lo mismo.

enum class CharacterAnimation { IDLE, RUN };

constexpr std::array<CharacterAnimation, 2> ALL_CHARACTER_ANIMATIONS = {CharacterAnimation::IDLE,
                                                                         CharacterAnimation::RUN};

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

// Strip del cuerpo base y de la capa de pelo de una animación, relativos a la
// carpeta de assets. El pelado no tiene capa de pelo: devuelve "".
std::string character_body_strip(CharacterAnimation animacion);
std::string character_hair_strip(Hairstyle peinado, CharacterAnimation animacion);

#endif