#include "map_renderer.h"

#include <algorithm>
#include <tuple>
#include <utility>
#include <vector>

#include "../common/resources_path.h"

MapRenderer::MapRenderer(SDL2pp::Renderer& renderer): renderer(renderer) {}

SDL2pp::Texture& MapRenderer::texture(const std::string& archivo) {
    auto it = texturas.find(archivo);
    if (it == texturas.end()) {
        it = texturas.emplace(std::piecewise_construct, std::forward_as_tuple(archivo),
                              std::forward_as_tuple(renderer, resource(archivo)))
                     .first;
    }
    return it->second;
}

void MapRenderer::draw_sprite(const SpriteRef& sprite, const SDL2pp::Rect& destino) {
    SDL2pp::Texture& textura = texture(sprite.archivo);
    if (sprite.ancho == 0) {
        renderer.Copy(textura, SDL2pp::NullOpt, destino);  // La imagen entera.
    } else {
        renderer.Copy(textura, SDL2pp::Rect(sprite.x, sprite.y, sprite.ancho, sprite.alto),
                      destino);
    }
}

void MapRenderer::render(const Zone& zona, const SoilTiles& tierra, const Camera& camara) {
    draw_ground(zona, camara);
    draw_soil(zona, tierra, camara);
    draw_objects(zona, camara);
}

void MapRenderer::draw_ground(const Zone& zona, const Camera& camara) {
    const int tam = camara.get_tile_size();
    const TileRange visibles = camara.visible_tiles(zona.get_width(), zona.get_height());
    for (int y = visibles.primera_y; y <= visibles.ultima_y; ++y) {
        for (int x = visibles.primera_x; x <= visibles.ultima_x; ++x) {
            const GroundType suelo =
                    zona.get_ground(static_cast<int16_t>(x), static_cast<int16_t>(y));
            const ScreenPoint esquina = camara.to_screen(x, y);
            draw_sprite(ground_sprite_ref(suelo), SDL2pp::Rect(esquina.x, esquina.y, tam, tam));
        }
    }
}

void MapRenderer::draw_soil(const Zone& zona, const SoilTiles& tierra, const Camera& camara) {
    // La tierra arada es de la granja: en otra zona esas baldosas son otra cosa.
    if (zona.get_kind() != ZoneKind::FARM) {
        return;
    }
    const int tam = camara.get_tile_size();
    for (const auto& [baldosa, estado]: tierra) {
        if (!estado.treated) {
            continue;
        }
        // Un cultivo que no necesita agua es porque ya lo regaron.
        const bool regada = estado.has_crop && !estado.needs_watering;
        const ScreenPoint esquina = camara.to_screen(baldosa.first, baldosa.second);
        draw_sprite(tilled_soil_sprite_ref(regada), SDL2pp::Rect(esquina.x, esquina.y, tam, tam));
    }
}

void MapRenderer::draw_objects(const Zone& zona, const Camera& camara) {
    // De arriba hacia abajo según dónde apoya cada objeto (su última fila), así
    // los que están más abajo tapan a los de atrás.
    std::vector<MapObject> objetos = zona.get_objects();
    std::sort(objetos.begin(), objetos.end(), [](const MapObject& a, const MapObject& b) {
        return a.y + object_size(a.type).height < b.y + object_size(b.type).height;
    });

    const int tam = camara.get_tile_size();
    const TileRange visibles = camara.visible_tiles(zona.get_width(), zona.get_height());
    for (const MapObject& objeto: objetos) {
        const std::optional<SpriteRef> sprite = object_sprite_ref(objeto.type);
        if (!sprite) {
            continue;  // Marcador para el server: no se ve en el juego.
        }
        const ObjectSize medida = object_size(objeto.type);
        const bool visible = objeto.x <= visibles.ultima_x && objeto.y <= visibles.ultima_y &&
                             objeto.x + medida.width > visibles.primera_x &&
                             objeto.y + medida.height > visibles.primera_y;
        if (!visible) {
            continue;
        }
        const ScreenPoint esquina = camara.to_screen(objeto.x, objeto.y);
        draw_sprite(*sprite,
                    SDL2pp::Rect(esquina.x, esquina.y, medida.width * tam, medida.height * tam));
    }
}
