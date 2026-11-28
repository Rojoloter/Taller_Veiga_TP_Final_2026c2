#ifndef MAP_SPRITES_H
#define MAP_SPRITES_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../common/game/crop_type.h"
#include "../../common/game/mineral_type.h"
#include "../../common/map/map.h"
#include "../../common/messages/mine_events.h"
#include "../../common/messages/types.h"
#include "../../common/messages/world_events.h"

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

// El mismo tipo de suelo se ve distinto según la zona: dentro de la cabaña el
// camino es el piso de madera y la pared es de tablas, no la de la mazmorra.
SpriteRef ground_sprite_ref(GroundType tipo, ZoneKind zona);

// nullopt: el objeto no se dibuja en el juego. Son marcadores para el server
// (puntos de aparición de enemigos y minerales, y las salidas entre zonas).
std::optional<SpriteRef> object_sprite_ref(ObjectType tipo);

// Tierra arada de la granja: más oscura si el cultivo que tiene está regado.
SpriteRef tilled_soil_sprite_ref(bool regada);

// Un cultivo plantado: un brote mientras crece y la planta madura cuando está
// lista para cosechar (el server no manda la etapa exacta de crecimiento).
SpriteRef crop_sprite_ref(CropType cultivo, bool listo);

// Un frame de un animal de la granja: la primera fila de su hoja de sprites
// (la vaca de costado, la gallina de frente), que se repite en loop. La vaca
// mide 32x32 y la gallina 16x16: se dibujan apoyados en su baldosa.
constexpr int FRAMES_ANIMAL = 4;
SpriteRef animal_sprite_ref(AnimalKind tipo, int frame);
// Píxeles transparentes arriba del animal en su frame (la vaca ocupa solo la
// parte de abajo de su cuadro de 32x32): para apoyar el "!" sobre el animal.
int animal_top_margin(AnimalKind tipo);

// Globo "!" que se dibuja sobre un cultivo listo para cosechar.
SpriteRef ready_icon_sprite_ref();

// Una roca con mineral de la mina: la mediana de cada fila de ore.png. Mide
// 24x22: se dibuja ocupando su baldosa.
SpriteRef mineral_rock_sprite_ref(MineralType mineral);

// Los enemigos de la mina. Vivos se animan en el lugar (la tira "idle", o la
// de "ataque" si tiene a un jugador en su rango); muertos se dibuja el último
// cuadro de su muerte (el cuerpo en el piso). Cada cuadro viene recortado
// alrededor del personaje, con los pies en el borde de abajo: se dibuja al
// doble, apoyado en el centro de su baldosa.
int enemy_frame_count(EnemyType tipo, bool vivo, bool atacando);
// `frame` se toma módulo la cantidad de cuadros.
SpriteRef enemy_sprite_ref(EnemyType tipo, bool vivo, bool atacando, int frame);

// El botín que sueltan los enemigos: una moneda que gira. El server no dice qué
// hay (oro o plata): se ve igual. `frame` se toma módulo FRAMES_BOTIN.
constexpr int FRAMES_BOTIN = 4;
SpriteRef loot_sprite_ref(int frame);

// Una llama de la mina (la que tira la calavera o la del lanzallamas): un
// mismo sprite, que se tiñe según el color (ver MapRenderer::draw_flames).
SpriteRef flame_sprite_ref();

// Un cofre abandonado de la mina: cerrado, o abierto (ya se sacó el oro). Mide
// 16x16: se dibuja ocupando su baldosa.
SpriteRef mine_chest_sprite_ref(bool abierto);

// Una mancha de sangre de la mina. No hay sprite: se dibuja con rectángulos, en
// píxeles de una baldosa de 16x16 (se estiran al tamaño de la baldosa).
struct BloodDrop {
    int x;
    int y;
    int ancho;
    int alto;
    bool clara;  // El centro, más claro (todavía fresca).
};
// La forma depende de la baldosa (siempre la misma para la misma baldosa), así
// no todas las manchas son iguales.
std::vector<BloodDrop> blood_stain_shape(const Position& baldosa);
// Lo que dura una mancha en el piso (lo mismo que en el server: el vampiro
// revive cuando se seca). En el último segundo se desvanece.
constexpr uint32_t DURACION_SANGRE_MS = 3000;
// Qué tan opaca se ve una mancha que apareció hace `transcurrido_ms`.
uint8_t blood_alpha(uint32_t transcurrido_ms);

// Un mueble de la granja o de la cabaña (el cofre y la cama también lo son). El
// mismo recorte es su ícono en la barra de inventario. nullopt si `tipo` no es un mueble
// (is_furniture).
std::optional<SpriteRef> furniture_sprite_ref(ItemType tipo);

#endif
