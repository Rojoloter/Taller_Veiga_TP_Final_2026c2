#ifndef CHARACTER_PAINTER_H
#define CHARACTER_PAINTER_H

#include <map>
#include <utility>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "character.h"
#include "character_strips.h"

// Dibuja personajes en la ventana de SDL: el cuerpo base y encima la capa del
// peinado.
// Carga todos los strips al crearse (si falta un asset se nota enseguida) y
// después solo recorta y dibuja.
class CharacterPainter {
    SDL2pp::Renderer& renderer;
    std::map<CharacterAnimation, SDL2pp::Texture> cuerpos;
    std::map<std::pair<Hairstyle, CharacterAnimation>, SDL2pp::Texture> peinados;

public:
    // Lanza std::runtime_error si falta algún sprite en la carpeta de assets.
    explicit CharacterPainter(SDL2pp::Renderer& renderer);

    // Dibuja el frame de la animación. Los sprites miran a la derecha, espejado los da vuelta.
    void draw(Hairstyle peinado, CharacterAnimation animacion, int frame, const SDL2pp::Point& pies,
              bool espejado, int escala);

    // Dibuja al personaje acostado y un poco oscurecido (inconsciente): el
    // primer frame de IDLE girado 90 grados sobre los pies.
    void draw_lying(Hairstyle peinado, const SDL2pp::Point& pies, bool espejado, int escala);

    CharacterPainter(const CharacterPainter&) = delete;
    CharacterPainter& operator=(const CharacterPainter&) = delete;
};

#endif
