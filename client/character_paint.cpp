#include "character_paint.h"
#include <string>
#include <tuple>

#include "../common/resources_path.h"

CharacterPainter::CharacterPainter(SDL2pp::Renderer& renderer): renderer(renderer) {
    for (const CharacterAnimation animacion: ALL_CHARACTER_ANIMATIONS) {
       cuerpos.emplace(std::piecewise_construct, std::forward_as_tuple(animacion),
                        std::forward_as_tuple(renderer,
                                              resource(character_body_strip(animacion))));

        for (const Hairstyle peinado: ALL_HAIRSTYLES) {
            const std::string capa = character_hair_strip(peinado, animacion);
            if (capa.empty()) {
                continue;  // El pelado no tiene capa de pelo.
            }
            peinados.emplace(std::piecewise_construct,
                             std::forward_as_tuple(peinado, animacion),
                             std::forward_as_tuple(renderer, resource(capa)));
        }
    }
}

void CharacterPainter::draw(Hairstyle peinado, CharacterAnimation animacion, int frame,
                          const SDL2pp::Point& pies, bool espejado, int escala) {
    const int x = CHARACTER_FRAME_WIDTH * (frame % character_frame_count(animacion)) +
                  CHARACTER_AREA_X;
    const SDL2pp::Rect origen(x, CHARACTER_AREA_Y, CHARACTER_AREA_SIZE, CHARACTER_AREA_SIZE);
    const SDL2pp::Rect destino(pies.x - CHARACTER_FEET_X * escala,
                               pies.y - CHARACTER_FEET_Y * escala,
                               CHARACTER_AREA_SIZE * escala, CHARACTER_AREA_SIZE * escala);
    const int giro = espejado ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;

    renderer.Copy(cuerpos.at(animacion), origen, destino, 0.0, SDL2pp::NullOpt, giro);

    const auto capa = peinados.find({peinado, animacion});
    if (capa != peinados.end()) {
        renderer.Copy(capa->second, origen, destino, 0.0, SDL2pp::NullOpt, giro);
    }
}