#ifndef MAP_RENDERER_H
#define MAP_RENDERER_H

#include <map>
#include <string>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../common/map.h"

#include "camera.h"
#include "game_state.h"
#include "map_sprites.h"

// Dibuja una zona del mapa (suelo y objetos) en la ventana de SDL, a través de
// la cámara. Solo dibuja lo que entra en la vista.
class MapRenderer {
    SDL2pp::Renderer& renderer;
    // Una textura por archivo de assets, cargada la primera vez que se usa.
    std::map<std::string, SDL2pp::Texture> texturas;

    // La textura del archivo. Lanza std::runtime_error si el archivo no existe.
    SDL2pp::Texture& texture(const std::string& archivo);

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
