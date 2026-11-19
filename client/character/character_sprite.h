#ifndef CHARACTER_SPRITE_H
#define CHARACTER_SPRITE_H

#include <QPixmap>

#include "character.h"
#include "character_strips.h"

// Arma un frame de la animación de reposo de un personaje: dibuja el cuerpo
// base y encima la capa del peinado. Lo recorta al personaje (el frame
// original es casi todo transparente) y lo agranda `escala` veces sin suavizar,
// para que el pixel art se vea nítido.
// Los sprites se leen de la carpeta de assets (ver common/resources_path.h). Lanza
// std::runtime_error si falta alguno.
QPixmap character_frame(Hairstyle peinado, int frame, int escala);

#endif
