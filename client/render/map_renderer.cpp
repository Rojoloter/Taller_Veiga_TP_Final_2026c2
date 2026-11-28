#include "map_renderer.h"

#include <algorithm>
#include <iterator>
#include <string>
#include <vector>

#include "../../common/game/furniture_rules.h"
#include "../hud/item_sprites.h"
#include "../hud/status_bar.h"

namespace {

constexpr int TAM_TEXTO_RECOLECCION = 12;
constexpr int TAM_ICONO_RECOLECCION = 24;
constexpr int SUBIDA_RECOLECCION = 28;  // Píxeles que sube el ícono en toda su duración.

}  // namespace

MapRenderer::MapRenderer(SDL2pp::Renderer& renderer):
        renderer(renderer), texturas(renderer), texto(renderer, TAM_TEXTO_RECOLECCION) {}

void MapRenderer::draw_sprite(const SpriteRef& sprite, const SDL2pp::Rect& destino) {
    SDL2pp::Texture& textura = texturas.get(sprite.archivo);
    if (sprite.ancho == 0) {
        renderer.Copy(textura, SDL2pp::NullOpt, destino);  // La imagen entera.
    } else {
        renderer.Copy(textura, SDL2pp::Rect(sprite.x, sprite.y, sprite.ancho, sprite.alto),
                      destino);
    }
}

void MapRenderer::render(
        const Zone& zona, const SoilTiles& tierra, const std::vector<AnimalInfo>& animales,
        const std::vector<FurnitureInfo>& muebles, const std::vector<RockInfo>& rocas,
        const std::vector<MineChestInfo>& cofres, const std::vector<Position>& sangre,
        const std::vector<EnemyInfo>& enemigos, const std::vector<Position>& botines,
        const std::vector<FlameInfo>& llamas, const Camera& camara) {
    draw_ground(zona, camara);
    draw_soil(zona, tierra, camara);
    draw_furniture(zona, muebles, camara);
    draw_rocks(rocas, camara);
    draw_mine_chests(cofres, camara);
    draw_blood(sangre, camara);  // En el piso: debajo de los enemigos.
    draw_enemies(enemigos, camara);
    draw_loot(botines, camara);   // Encima del cuerpo del enemigo que lo soltó.
    draw_flames(llamas, camara);  // Encima de todo: vuelan por el cuarto.
    draw_animals(zona, animales, camara);
    draw_objects(zona, camara);
}

void MapRenderer::draw_furniture(const Zone& zona, const std::vector<FurnitureInfo>& muebles,
                                 const Camera& camara) {
    // Solo los de esta zona: los de la cabaña no se ven desde la granja ni al
    // revés (sus baldosas son de otro mapa).
    std::vector<FurnitureInfo> orden;
    std::copy_if(muebles.begin(), muebles.end(), std::back_inserter(orden),
                 [&zona](const FurnitureInfo& mueble) { return mueble.zone == zona.get_kind(); });
    // Primero lo que se pisa; después de arriba hacia abajo según la última
    // fila, así los de más abajo tapan a los de atrás.
    std::sort(orden.begin(), orden.end(), [](const FurnitureInfo& a, const FurnitureInfo& b) {
        const bool a_se_pisa = is_walkable_furniture(a.type);
        const bool b_se_pisa = is_walkable_furniture(b.type);
        if (a_se_pisa != b_se_pisa) {
            return a_se_pisa;
        }
        return a.pos.y + furniture_size(a.type).height < b.pos.y + furniture_size(b.type).height;
    });

    const int tam = camara.get_tile_size();
    for (const FurnitureInfo& mueble: orden) {
        const std::optional<SpriteRef> sprite = furniture_sprite_ref(mueble.type);
        if (!sprite) {
            continue;
        }
        const FurnitureSize medida = furniture_size(mueble.type);
        const ScreenPoint esquina = camara.to_screen(mueble.pos.x, mueble.pos.y);
        const SDL2pp::Rect lugar(esquina.x, esquina.y, medida.width * tam, medida.height * tam);
        if (is_walkable_furniture(mueble.type)) {
            draw_sprite(*sprite, lugar);
            continue;
        }
        // 16 px de asset = una baldosa; centrado y apoyado en el borde de abajo.
        const int ancho = sprite->ancho * tam / 16;
        const int alto = sprite->alto * tam / 16;
        draw_sprite(*sprite, SDL2pp::Rect(lugar.x + (lugar.w - ancho) / 2, lugar.y + lugar.h - alto,
                                          ancho, alto));
    }
}

void MapRenderer::draw_animals(const Zone& zona, const std::vector<AnimalInfo>& animales,
                               const Camera& camara) {
    // Los animales viven en la granja: en otra zona esas baldosas son otra cosa.
    if (zona.get_kind() != ZoneKind::FARM) {
        return;
    }
    // Cada frame dura FRAME_ANIMAL_MS; el id desfasa a cada animal, así no se
    // mueven todos a la vez.
    constexpr Uint32 FRAME_ANIMAL_MS = 300;
    const Uint32 ahora = SDL_GetTicks();
    const int tam = camara.get_tile_size();
    for (const AnimalInfo& animal: animales) {
        const int frame = static_cast<int>(ahora / FRAME_ANIMAL_MS) + animal.id;
        const SpriteRef sprite = animal_sprite_ref(animal.kind, frame);
        // Mismo aumento que las baldosas (16 px de asset = una baldosa); los pies
        // apoyan en el centro del borde inferior de su baldosa (la vaca, que es
        // más grande, sobresale a los costados).
        const int ancho = sprite.ancho * tam / 16;
        const int alto = sprite.alto * tam / 16;
        const ScreenPoint esquina = camara.to_screen(animal.pos.x, animal.pos.y);
        const SDL2pp::Rect destino(esquina.x + (tam - ancho) / 2, esquina.y + tam - alto, ancho,
                                   alto);
        draw_sprite(sprite, destino);
        if (animal.has_product) {
            // El "!" va sobre la parte visible del animal, no sobre su cuadro.
            const int margen = animal_top_margin(animal.kind) * tam / 16;
            draw_ready_icon(
                    SDL2pp::Rect(destino.x, destino.y + margen, destino.w, destino.h - margen));
        }
    }
}

void MapRenderer::draw_rocks(const std::vector<RockInfo>& rocas, const Camera& camara) {
    const int tam = camara.get_tile_size();
    for (const RockInfo& roca: rocas) {
        const SpriteRef sprite = mineral_rock_sprite_ref(roca.mineral);
        // Ocupa el ancho de su baldosa, apoyada en el borde de abajo.
        const int alto = sprite.alto * tam / sprite.ancho;
        const ScreenPoint esquina = camara.to_screen(roca.pos.x, roca.pos.y);
        draw_sprite(sprite, SDL2pp::Rect(esquina.x, esquina.y + tam - alto, tam, alto));
    }
}

void MapRenderer::draw_mine_chests(const std::vector<MineChestInfo>& cofres, const Camera& camara) {
    const int tam = camara.get_tile_size();
    for (const MineChestInfo& cofre: cofres) {
        const ScreenPoint esquina = camara.to_screen(cofre.pos.x, cofre.pos.y);
        draw_sprite(mine_chest_sprite_ref(cofre.opened),
                    SDL2pp::Rect(esquina.x, esquina.y, tam, tam));
    }
}

void MapRenderer::draw_blood(const std::vector<Position>& manchas, const Camera& camara) {
    const Uint32 ahora = SDL_GetTicks();
    // Se olvidan las que ya no están (se secaron, o salí del nivel).
    std::map<std::pair<int, int>, Uint32> vistas;
    for (const Position& mancha: manchas) {
        const auto clave = std::make_pair(mancha.x, mancha.y);
        const auto antes = sangre_vista.find(clave);
        vistas[clave] = antes == sangre_vista.end() ? ahora : antes->second;
    }
    sangre_vista = std::move(vistas);

    const int tam = camara.get_tile_size();
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    for (const Position& mancha: manchas) {
        const Uint8 alfa = blood_alpha(ahora - sangre_vista[{mancha.x, mancha.y}]);
        const ScreenPoint esquina = camara.to_screen(mancha.x, mancha.y);
        for (const BloodDrop& gota: blood_stain_shape(mancha)) {
            if (gota.clara) {
                renderer.SetDrawColor(170, 25, 30, alfa);
            } else {
                renderer.SetDrawColor(110, 10, 15, alfa);
            }
            renderer.FillRect(SDL2pp::Rect(esquina.x + gota.x * tam / 16,
                                           esquina.y + gota.y * tam / 16, gota.ancho * tam / 16,
                                           gota.alto * tam / 16));
        }
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}

void MapRenderer::draw_enemies(const std::vector<EnemyInfo>& enemigos, const Camera& camara) {
    // Cada cuadro dura FRAME_ENEMIGO_MS; el id desfasa a cada uno, así no se
    // mueven todos a la vez.
    constexpr Uint32 FRAME_ENEMIGO_MS = 150;
    // La vampira y el vampiro usan el mismo sprite: a ella se la tiñe.
    const SDL_Color TINTE_VAMPIRA{255, 160, 200, 255};

    std::vector<EnemyInfo> orden = enemigos;
    std::sort(orden.begin(), orden.end(),
              [](const EnemyInfo& a, const EnemyInfo& b) { return a.pos.y < b.pos.y; });

    const Uint32 ahora = SDL_GetTicks();
    const int tam = camara.get_tile_size();
    for (const EnemyInfo& enemigo: orden) {
        const int frame = static_cast<int>(ahora / FRAME_ENEMIGO_MS) + enemigo.id;
        const SpriteRef sprite =
                enemy_sprite_ref(enemigo.type, enemigo.alive, enemigo.attacking, frame);
        // Al doble (como el mapa), centrado en la baldosa y con los pies en su borde de abajo.
        const int ancho = sprite.ancho * tam / 16;
        const int alto = sprite.alto * tam / 16;
        const ScreenPoint esquina = camara.to_screen(enemigo.pos.x, enemigo.pos.y);
        const SDL2pp::Rect destino(esquina.x + (tam - ancho) / 2, esquina.y + tam - alto, ancho,
                                   alto);
        SDL2pp::Texture& textura = texturas.get(sprite.archivo);
        const bool vampira = enemigo.type == EnemyType::VAMPIRE_WOMAN;
        if (vampira) {
            textura.SetColorMod(TINTE_VAMPIRA.r, TINTE_VAMPIRA.g, TINTE_VAMPIRA.b);
        }
        draw_sprite(sprite, destino);
        if (vampira) {
            textura.SetColorMod(255, 255, 255);  // La textura es compartida con el vampiro.
        }
        if (status_bar::shows_enemy_health(enemigo)) {
            draw_enemy_health(enemigo, SDL2pp::Rect(esquina.x, destino.y, tam, destino.h));
        }
    }
}

void MapRenderer::draw_enemy_health(const EnemyInfo& enemigo, const SDL2pp::Rect& sobre) {
    // Una barra finita, centrada arriba del enemigo, con borde oscuro.
    const int ancho = sobre.w * 3 / 4;
    const SDL2pp::Rect marco(sobre.x + (sobre.w - ancho) / 2, sobre.y - 7, ancho, 5);
    renderer.SetDrawColor(20, 20, 20, 255);
    renderer.FillRect(marco);
    const int lleno = status_bar::fill_width(enemigo.health, enemigo.max_health, marco.w - 2);
    const status_bar::BarColor color =
            status_bar::enemy_health_color(enemigo.health, enemigo.max_health);
    renderer.SetDrawColor(color.r, color.g, color.b, 255);
    renderer.FillRect(SDL2pp::Rect(marco.x + 1, marco.y + 1, lleno, marco.h - 2));
}

void MapRenderer::draw_loot(const std::vector<Position>& botines, const Camera& camara) {
    constexpr Uint32 FRAME_BOTIN_MS = 150;
    constexpr Uint32 MEDIO_REBOTE_MS = 400;
    const Uint32 ahora = SDL_GetTicks();
    const int tam = camara.get_tile_size();
    const int lado = tam * 3 / 4;  // La moneda ocupa tres cuartos de la baldosa.
    for (const Position& botin: botines) {
        // La posición desfasa a cada moneda, así no giran todas juntas.
        const int frame = static_cast<int>(ahora / FRAME_BOTIN_MS) + botin.x + botin.y;
        const int rebote = (ahora / MEDIO_REBOTE_MS) % 2 == 0 ? 0 : -2;
        const ScreenPoint esquina = camara.to_screen(botin.x, botin.y);
        draw_sprite(loot_sprite_ref(frame),
                    SDL2pp::Rect(esquina.x + (tam - lado) / 2,
                                 esquina.y + (tam - lado) / 2 + rebote, lado, lado));
    }
}

void MapRenderer::draw_flames(const std::vector<FlameInfo>& llamas, const Camera& camara) {
    const int tam = camara.get_tile_size();
    const int lado = tam * 3 / 4;  // Ocupa tres cuartos de la baldosa, centrada.
    const SpriteRef sprite = flame_sprite_ref();
    SDL2pp::Texture& textura = texturas.get(sprite.archivo);
    for (const FlameInfo& llama: llamas) {
        // Un solo sprite: se tiñe según el color, como la vampira con el vampiro.
        const bool verde = llama.color == FlameColor::GREEN;
        if (verde) {
            textura.SetColorMod(140, 255, 140);
        } else {
            textura.SetColorMod(140, 190, 255);
        }
        const ScreenPoint esquina = camara.to_screen(llama.pos.x, llama.pos.y);
        draw_sprite(sprite, SDL2pp::Rect(esquina.x + (tam - lado) / 2, esquina.y + (tam - lado) / 2,
                                         lado, lado));
    }
    textura.SetColorMod(255, 255, 255);
}

void MapRenderer::draw_ready_icon(const SDL2pp::Rect& sobre) {
    // Arriba a la derecha de lo que está listo, al doble de tamaño (como el mapa).
    SDL2pp::Texture& globo = texturas.get(ready_icon_sprite_ref().archivo);
    const int ancho = globo.GetWidth() * 2;
    const int alto = globo.GetHeight() * 2;
    renderer.Copy(globo, SDL2pp::NullOpt,
                  SDL2pp::Rect(sobre.x + sobre.w - ancho, sobre.y - alto / 2, ancho, alto));
}

void MapRenderer::draw_ground(const Zone& zona, const Camera& camara) {
    const int tam = camara.get_tile_size();
    const TileRange visibles = camara.visible_tiles(zona.get_width(), zona.get_height());
    for (int y = visibles.primera_y; y <= visibles.ultima_y; ++y) {
        for (int x = visibles.primera_x; x <= visibles.ultima_x; ++x) {
            const GroundType suelo =
                    zona.get_ground(static_cast<int16_t>(x), static_cast<int16_t>(y));
            const ScreenPoint esquina = camara.to_screen(x, y);
            draw_sprite(ground_sprite_ref(suelo, zona.get_kind()),
                        SDL2pp::Rect(esquina.x, esquina.y, tam, tam));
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
        const SDL2pp::Rect destino(esquina.x, esquina.y, tam, tam);
        draw_sprite(tilled_soil_sprite_ref(regada), destino);
        if (estado.has_crop) {
            draw_crop(estado, destino);
        }
    }
}

void MapRenderer::draw_crop(const SoilUpdatedEvent& estado, const SDL2pp::Rect& baldosa) {
    draw_sprite(crop_sprite_ref(estado.crop, estado.ready), baldosa);

    // Los avisos van arriba a la derecha de la baldosa, al doble de tamaño
    // (como todo el mapa).
    if (estado.ready) {
        draw_ready_icon(baldosa);
    } else if (estado.needs_watering) {
        draw_water_drop(baldosa.x + baldosa.w - 10, baldosa.y - 6);
    }
}

void MapRenderer::draw_water_drop(int x, int y) {
    // Una gota de 8x12: punta arriba, panza redonda abajo, con borde oscuro y brillo.
    renderer.SetDrawColor(20, 50, 110, 255);
    renderer.FillRect(SDL2pp::Rect(x + 3, y, 2, 2));
    renderer.FillRect(SDL2pp::Rect(x + 2, y + 2, 4, 2));
    renderer.FillRect(SDL2pp::Rect(x + 1, y + 4, 6, 2));
    renderer.FillRect(SDL2pp::Rect(x, y + 6, 8, 4));
    renderer.FillRect(SDL2pp::Rect(x + 1, y + 10, 6, 2));
    renderer.SetDrawColor(70, 150, 240, 255);
    renderer.FillRect(SDL2pp::Rect(x + 3, y + 2, 2, 2));
    renderer.FillRect(SDL2pp::Rect(x + 2, y + 4, 4, 2));
    renderer.FillRect(SDL2pp::Rect(x + 1, y + 6, 6, 4));
    renderer.FillRect(SDL2pp::Rect(x + 2, y + 10, 4, 1));
    renderer.SetDrawColor(200, 230, 255, 255);
    renderer.FillRect(SDL2pp::Rect(x + 2, y + 6, 2, 2));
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

void MapRenderer::draw_collect_popups(const Zone& zona,
                                      const std::vector<CollectPopup>& recolecciones,
                                      const Camera& camara, Uint32 ahora) {
    if (zona.get_kind() != ZoneKind::FARM) {
        return;
    }
    const int tam = camara.get_tile_size();
    for (const CollectPopup& popup: recolecciones) {
        const std::optional<SpriteRef> icono = item_sprite_ref(popup.item, ItemQuality::NONE);
        if (!icono) {
            continue;
        }
        // De 0 a 1 a lo largo de su duración: sube y, en la segunda mitad, se desvanece.
        const float avance = std::min(1.0f, static_cast<float>(ahora - popup.inicio) /
                                                    static_cast<float>(CollectPopups::DURACION_MS));
        const int subida = static_cast<int>(avance * SUBIDA_RECOLECCION);
        const Uint8 opacidad =
                avance < 0.5f ? 255 : static_cast<Uint8>(255 * (1.0f - avance) * 2.0f);

        const ScreenPoint esquina = camara.to_screen(popup.pos.x, popup.pos.y);
        const int x = esquina.x + (tam - TAM_ICONO_RECOLECCION) / 2;
        const int y = esquina.y - TAM_ICONO_RECOLECCION / 2 - subida;
        SDL2pp::Texture& textura = texturas.get(icono->archivo);
        textura.SetAlphaMod(opacidad);
        draw_sprite(*icono, SDL2pp::Rect(x, y, TAM_ICONO_RECOLECCION, TAM_ICONO_RECOLECCION));
        textura.SetAlphaMod(255);  // La textura es compartida: se deja como estaba.

        if (popup.cantidad > 0 && opacidad > 0) {
            const std::string cantidad = "+" + std::to_string(popup.cantidad);
            const int texto_x = x + TAM_ICONO_RECOLECCION + 2;
            const int texto_y = y + (TAM_ICONO_RECOLECCION - texto.measure(cantidad).y) / 2;
            texto.draw(cantidad, texto_x + 1, texto_y + 1, SDL_Color{0, 0, 0, opacidad});
            texto.draw(cantidad, texto_x, texto_y, SDL_Color{255, 255, 255, opacidad});
        }
    }
}
