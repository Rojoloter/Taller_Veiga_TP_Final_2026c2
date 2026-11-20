#include "character_paint.h"

#include <string>
#include <tuple>

#include "../../common/resources_path.h"

CharacterPainter::CharacterPainter(SDL2pp::Renderer& renderer): renderer(renderer) {
    for (const CharacterAnimation animacion: ALL_CHARACTER_ANIMATIONS) {
        cuerpos.emplace(std::piecewise_construct, std::forward_as_tuple(animacion),
                        std::forward_as_tuple(renderer, resource(character_body_strip(animacion))));

        for (const Hairstyle peinado: ALL_HAIRSTYLES) {
            const std::string capa = character_hair_strip(peinado, animacion);
            if (capa.empty()) {
                continue;  // El pelado no tiene capa de pelo.
            }
            peinados.emplace(std::piecewise_construct, std::forward_as_tuple(peinado, animacion),
                             std::forward_as_tuple(renderer, resource(capa)));
        }

        const std::string herramienta = character_tool_strip(animacion);
        if (!herramienta.empty()) {
            herramientas.emplace(std::piecewise_construct, std::forward_as_tuple(animacion),
                                 std::forward_as_tuple(renderer, resource(herramienta)));
        }
    }
}

void CharacterPainter::draw(Hairstyle peinado, CharacterAnimation animacion, int frame,
                            const SDL2pp::Point& pies, bool espejado, int escala) {
    const CharacterArea area = character_area(animacion);
    const int x = CHARACTER_FRAME_WIDTH * (frame % character_frame_count(animacion)) + area.x;
    const SDL2pp::Rect origen(x, area.y, area.ancho, area.alto);
    // Espejado, los pies quedan del otro lado del recorte (en las acciones el
    // recorte no es simétrico: la herramienta sale más hacia adelante).
    const int pies_x = espejado ? area.ancho - area.pies_x : area.pies_x;
    const SDL2pp::Rect destino(pies.x - pies_x * escala, pies.y - area.pies_y * escala,
                               area.ancho * escala, area.alto * escala);
    const int giro = espejado ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;

    renderer.Copy(cuerpos.at(animacion), origen, destino, 0.0, SDL2pp::NullOpt, giro);

    const auto capa = peinados.find({peinado, animacion});
    if (capa != peinados.end()) {
        renderer.Copy(capa->second, origen, destino, 0.0, SDL2pp::NullOpt, giro);
    }
    const auto herramienta = herramientas.find(animacion);
    if (herramienta != herramientas.end()) {
        renderer.Copy(herramienta->second, origen, destino, 0.0, SDL2pp::NullOpt, giro);
    }
}

void CharacterPainter::draw_lying(Hairstyle peinado, const SDL2pp::Point& pies, bool espejado,
                                  int escala) {
    // Un poco más oscuro, para que se note que no está bien.
    constexpr Uint8 OSCURECIDO = 170;
    constexpr double ACOSTADO = 90.0;  // Grados, en sentido horario.

    const SDL2pp::Rect origen(CHARACTER_AREA_X, CHARACTER_AREA_Y, CHARACTER_AREA_SIZE,
                              CHARACTER_AREA_SIZE);
    const SDL2pp::Rect destino(pies.x - CHARACTER_FEET_X * escala,
                               pies.y - CHARACTER_FEET_Y * escala, CHARACTER_AREA_SIZE * escala,
                               CHARACTER_AREA_SIZE * escala);
    // Gira sobre los pies: el cuerpo queda en el piso, hacia la derecha.
    const SDL2pp::Point eje(CHARACTER_FEET_X * escala, CHARACTER_FEET_Y * escala);
    const int giro = espejado ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;

    SDL2pp::Texture& cuerpo = cuerpos.at(CharacterAnimation::IDLE);
    cuerpo.SetColorMod(OSCURECIDO, OSCURECIDO, OSCURECIDO);
    renderer.Copy(cuerpo, origen, destino, ACOSTADO, eje, giro);
    cuerpo.SetColorMod(255, 255, 255);

    const auto capa = peinados.find({peinado, CharacterAnimation::IDLE});
    if (capa != peinados.end()) {
        capa->second.SetColorMod(OSCURECIDO, OSCURECIDO, OSCURECIDO);
        renderer.Copy(capa->second, origen, destino, ACOSTADO, eje, giro);
        capa->second.SetColorMod(255, 255, 255);
    }
}
