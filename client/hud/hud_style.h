#ifndef HUD_STYLE_H
#define HUD_STYLE_H

#include <SDL2pp/SDL2pp.hh>

// Estilo común de los recuadros del HUD (reloj, vida y energía): fondo oscuro
// semitransparente con borde dorado.
inline void draw_hud_box(SDL2pp::Renderer& renderer, const SDL2pp::Rect& caja) {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(20, 20, 20, 190);
    renderer.FillRect(caja);
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
    renderer.SetDrawColor(200, 170, 110, 255);
    renderer.DrawRect(caja);
}

#endif
