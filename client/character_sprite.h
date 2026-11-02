#ifndef CHARACTER_SPRITE_H
#define CHARACTER_SPRITE_H

#include <QPixmap>

#include "character.h"

// Cantidad de frames de la animación de reposo (IDLE).
constexpr int CHARACTER_IDLE_FRAMES = 9;

// Arma un frame de la animación de reposo de un personaje: dibuja el cuerpo
// base y encima la capa del peinado. Lo recorta al personaje (el frame
// original es casi todo transparente) y lo agranda `escala` veces sin suavizar,
// para que el pixel art se vea nítido.
// Los sprites vienen embebidos en el binario (ver client/resources/resources.qrc).
QPixmap character_frame(Hairstyle peinado, int frame, int escala);

#endif
