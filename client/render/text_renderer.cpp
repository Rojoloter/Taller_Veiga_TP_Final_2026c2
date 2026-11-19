#include "text_renderer.h"

#include "../../common/resources_path.h"

namespace {

const char* const FUENTE = "fonts/DejaVuSans.ttf";

}  // namespace

TextRenderer::TextRenderer(SDL2pp::Renderer& renderer, int tam_fuente):
        renderer(renderer), fuente(resource(FUENTE), tam_fuente) {}

SDL2pp::Point TextRenderer::measure(const std::string& texto) { return fuente.GetSizeUTF8(texto); }

void TextRenderer::draw(const std::string& texto, int x, int y, const SDL_Color& color) {
    if (texto.empty()) {
        return;  // SDL_ttf no puede crear una superficie de ancho 0.
    }
    SDL2pp::Texture textura(renderer, fuente.RenderUTF8_Blended(texto, color));
    renderer.Copy(textura, SDL2pp::NullOpt, SDL2pp::Point(x, y));
}

void TextRenderer::draw_centered(const std::string& texto, int x, int y, const SDL_Color& color) {
    draw(texto, x - measure(texto).x / 2, y, color);
}
