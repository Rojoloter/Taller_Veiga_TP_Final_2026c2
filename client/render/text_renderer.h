#ifndef TEXT_RENDERER_H
#define TEXT_RENDERER_H

#include <string>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

// Dibuja textos en la ventana de SDL con la fuente del juego
// (assets/fonts/DejaVuSans.ttf), en un tamaño fijo.
// SDL_ttf tiene que estar inicializado (SDL2pp::SDLTTF) mientras viva.
class TextRenderer {
    SDL2pp::Renderer& renderer;
    SDL2pp::Font fuente;

public:
    // Lanza std::runtime_error si no encuentra la fuente.
    TextRenderer(SDL2pp::Renderer& renderer, int tam_fuente);

    // Tamaño en píxeles que ocupa el texto (ancho y alto).
    SDL2pp::Point measure(const std::string& texto);

    // Dibuja el texto con su esquina superior izquierda en (x, y).
    void draw(const std::string& texto, int x, int y, const SDL_Color& color);

    // Dibuja el texto centrado horizontalmente en x.
    void draw_centered(const std::string& texto, int x, int y, const SDL_Color& color);

    TextRenderer(const TextRenderer&) = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;
};

#endif
