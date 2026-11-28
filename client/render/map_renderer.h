#ifndef MAP_RENDERER_H
#define MAP_RENDERER_H

#include <map>
#include <utility>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../../common/map/map.h"
#include "../../common/messages/mine_events.h"
#include "../../common/messages/types.h"
#include "../../common/messages/world_events.h"
#include "../game/collect_popups.h"
#include "../game/game_state.h"

#include "camera.h"
#include "map_sprites.h"
#include "text_renderer.h"
#include "texture_cache.h"

// Dibuja una zona del mapa (suelo y objetos) en la ventana de SDL, a través de
// la cámara. Solo dibuja lo que entra en la vista.
class MapRenderer {
    SDL2pp::Renderer& renderer;
    TextureCache texturas;
    TextRenderer texto;  // El "+N" de lo recolectado.
    // Cuándo vi aparecer cada mancha de sangre (el server no manda cuánto le
    // falta para secarse): para desvanecerla al final.
    std::map<std::pair<int, int>, Uint32> sangre_vista;

    // Copia el sprite estirándolo al rectángulo de destino.
    void draw_sprite(const SpriteRef& sprite, const SDL2pp::Rect& destino);

    void draw_ground(const Zone& zona, const Camera& camara);
    void draw_soil(const Zone& zona, const SoilTiles& tierra, const Camera& camara);
    // Las vacas y gallinas de la granja, cada una apoyada en su baldosa y
    // animada, con un "!" encima si tiene leche o huevos para recolectar.
    void draw_animals(const Zone& zona, const std::vector<AnimalInfo>& animales,
                      const Camera& camara);
    // El cultivo de una baldosa y, encima, el aviso de que necesita agua o de
    // que está listo para cosechar.
    void draw_crop(const SoilUpdatedEvent& estado, const SDL2pp::Rect& baldosa);
    // El globo "!" de que algo está listo (un cultivo, un animal con producto),
    // arriba a la derecha de `sobre`.
    void draw_ready_icon(const SDL2pp::Rect& sobre);
    // No hay ícono de gota en los assets: se dibuja con rectángulos.
    void draw_water_drop(int x, int y);
    // Los muebles de la zona (granja o cabaña). La alfombra (que se pisa) se estira a sus
    // baldosas y va debajo de todo; el resto se dibuja al mismo aumento que el
    // mapa, apoyado en su última fila (puede sobresalir hacia arriba).
    void draw_furniture(const Zone& zona, const std::vector<FurnitureInfo>& muebles,
                        const Camera& camara);
    // Las rocas con mineral de la mina, cada una ocupando su baldosa.
    void draw_rocks(const std::vector<RockInfo>& rocas, const Camera& camara);
    // Los cofres abandonados de la mina, cerrados o abiertos, cada uno en su baldosa.
    void draw_mine_chests(const std::vector<MineChestInfo>& cofres, const Camera& camara);
    // Las manchas de sangre de la mina, en el piso: se desvanecen al secarse.
    void draw_blood(const std::vector<Position>& manchas, const Camera& camara);
    // Los enemigos de la mina: vivos, animados en el lugar; muertos, el cuerpo.
    // Los de más abajo tapan a los de atrás.
    void draw_enemies(const std::vector<EnemyInfo>& enemigos, const Camera& camara);
    // La barra de vida de un enemigo herido, arriba de `sobre` (lo que ocupa su dibujo).
    void draw_enemy_health(const EnemyInfo& enemigo, const SDL2pp::Rect& sobre);
    // El botín tirado: una moneda girando que sube y baja un poco, para que se note.
    void draw_loot(const std::vector<Position>& botines, const Camera& camara);
    // Las llamas de la mina (la que tira la calavera y la del lanzallamas),
    // teñidas de azul o verde según su color.
    void draw_flames(const std::vector<FlameInfo>& llamas, const Camera& camara);
    void draw_objects(const Zone& zona, const Camera& camara);

public:
    explicit MapRenderer(SDL2pp::Renderer& renderer);

    // Dibuja el suelo, la tierra arada y los cultivos y los animales (solo en
    // la granja), los muebles de la zona, las rocas, los cofres y los enemigos de la
    // mina y los objetos.
    // `rocas`, `cofres`, `sangre`, `enemigos`, `botines` y `llamas`: los de esta
    // zona (vacíos fuera de la mina).
    void render(const Zone& zona, const SoilTiles& tierra, const std::vector<AnimalInfo>& animales,
                const std::vector<FurnitureInfo>& muebles, const std::vector<RockInfo>& rocas,
                const std::vector<MineChestInfo>& cofres, const std::vector<Position>& sangre,
                const std::vector<EnemyInfo>& enemigos, const std::vector<Position>& botines,
                const std::vector<FlameInfo>& llamas, const Camera& camara);

    // Los productos recién recolectados: el ícono sube desde el animal y se
    // desvanece, con el "+N" si los junté yo. Va encima de los jugadores (se
    // dibuja después que ellos). Solo en la granja.
    void draw_collect_popups(const Zone& zona, const std::vector<CollectPopup>& recolecciones,
                             const Camera& camara, Uint32 ahora);

    MapRenderer(const MapRenderer&) = delete;
    MapRenderer& operator=(const MapRenderer&) = delete;
};

#endif
