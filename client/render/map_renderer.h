#ifndef MAP_RENDERER_H
#define MAP_RENDERER_H

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../../common/map.h"
#include "../game/game_state.h"

#include "camera.h"
#include "map_sprites.h"
#include "texture_cache.h"

// Dibuja una zona del mapa (suelo y objetos) en la ventana de SDL, a través de
// la cámara. Solo dibuja lo que entra en la vista.
class MapRenderer {
    SDL2pp::Renderer& renderer;
    TextureCache texturas;

    // Copia el sprite estirándolo al rectángulo de destino.
    void draw_sprite(const SpriteRef& sprite, const SDL2pp::Rect& destino);

    void draw_ground(const Zone& zona, const Camera& camara);
    void draw_soil(const Zone& zona, const SoilTiles& tierra, const Camera& camara);
    void draw_objects(const Zone& zona, const Camera& camara);

public:
    explicit MapRenderer(SDL2pp::Renderer& renderer);

    // Dibuja el suelo, la tierra arada (solo en la granja) y los objetos.
    void render(const Zone& zona, const SoilTiles& tierra, const Camera& camara);

    MapRenderer(const MapRenderer&) = delete;
    MapRenderer& operator=(const MapRenderer&) = delete;
};

#endif
