#ifndef PIXEL_FONT_H
#define PIXEL_FONT_H

#include <string>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

// Fuente de píxeles 5x7 mínima para el HUD: dibuja con rectángulos, así no
// hace falta cargar una fuente (no hay .ttf en los assets). Soporta los
// dígitos, ':', espacio y las letras A, D, I, M y P, que alcanzan para
// "DIA 3" y "6:00 AM". Cualquier otro caracter se dibuja como espacio.
class PixelFont {
public:
static constexpr int GLYPH_WIDTH = 5;
static constexpr int GLYPH_HEIGHT = 7;
static constexpr int GLYPH_SPACING = 1;

// Ancho en píxeles que ocupa text al dibujarlo con el scale dado.
static int text_width(const std::string& text, int scale);

static void draw_text(SDL2pp::Renderer& renderer, const std::string& text, int x, int y, int scale,
SDL_Color color);

};

#endif