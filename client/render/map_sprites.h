#ifndef MAP_SPRITES_H
#define MAP_SPRITES_H

#include <optional>
#include <string>

#include "../../common/crop_type.h"
#include "../../common/map.h"

// Dónde está el sprite de un suelo u objeto del mapa: archivo relativo a la
// carpeta de assets y recorte en píxeles. Con ancho 0 se usa la imagen entera.
struct SpriteRef {
    std::string archivo;
    int x;
    int y;
    int ancho;
    int alto;
};

// Son los mismos recortes que usa el editor (editor/editor_sprites.cpp), así
// el juego se ve igual a lo que se diseña en el editor.
// TODO: unificar estas tablas con las del editor en common/.

SpriteRef ground_sprite_ref(GroundType tipo);

// nullopt: el objeto no se dibuja en el juego. Son marcadores para el server
// (puntos de aparición de enemigos y minerales, y las salidas entre zonas).
std::optional<SpriteRef> object_sprite_ref(ObjectType tipo);

// Tierra arada de la granja: más oscura si el cultivo que tiene está regado.
SpriteRef tilled_soil_sprite_ref(bool regada);

// Un cultivo plantado: un brote mientras crece y la planta madura cuando está
// lista para cosechar (el server no manda la etapa exacta de crecimiento).
SpriteRef crop_sprite_ref(CropType cultivo, bool listo);

// Globo "!" que se dibuja sobre un cultivo listo para cosechar.
SpriteRef ready_icon_sprite_ref();

#endif
