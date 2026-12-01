#include "settings_panel_view.h"

#include <algorithm>
#include <string>

namespace {

constexpr int TAM_TITULO = 22;
constexpr int TAM_TEXTO = 16;

const SDL_Color COLOR_TEXTO{240, 234, 214, 255};
const SDL_Color COLOR_CODIGO{255, 214, 102, 255};
const SDL_Color FONDO_PANEL{58, 42, 30, 235};
const SDL_Color BORDE_PANEL{196, 150, 94, 255};
const SDL_Color FONDO_BOTON{110, 78, 48, 255};
const SDL_Color FONDO_SLIDER{30, 22, 16, 255};
const SDL_Color RELLENO_SLIDER{126, 184, 92, 255};

SDL2pp::Rect to_rect(const PanelRect& r) { return SDL2pp::Rect(r.x, r.y, r.ancho, r.alto); }

}  // namespace

SettingsPanelView::SettingsPanelView(SDL2pp::Renderer& renderer):
        renderer(renderer), titulo(renderer, TAM_TITULO), texto(renderer, TAM_TEXTO) {}

void SettingsPanelView::draw_box(const PanelRect& caja, const SDL_Color& relleno,
                                 const SDL_Color& borde) {
    renderer.SetDrawColor(relleno.r, relleno.g, relleno.b, relleno.a);
    renderer.FillRect(to_rect(caja));
    renderer.SetDrawColor(borde.r, borde.g, borde.b, borde.a);
    renderer.DrawRect(to_rect(caja));
}

void SettingsPanelView::draw_slider(const std::string& nombre, const PanelRect& slider,
                                    int volumen) {
    texto.draw(nombre, slider.x - 96, slider.y - 2, COLOR_TEXTO);
    draw_box(slider, FONDO_SLIDER, BORDE_PANEL);
    const int lleno = slider.ancho * volumen / AudioSettings::VOLUMEN_MAXIMO;
    renderer.SetDrawColor(RELLENO_SLIDER.r, RELLENO_SLIDER.g, RELLENO_SLIDER.b, 255);
    renderer.FillRect(
            SDL2pp::Rect(slider.x + 1, slider.y + 1, std::max(lleno - 2, 0), slider.alto - 2));
    texto.draw(std::to_string(volumen) + "%", slider.x + slider.ancho + 10, slider.y - 2,
               COLOR_TEXTO);
}

void SettingsPanelView::draw_button(const std::string& etiqueta, const PanelRect& boton) {
    draw_box(boton, FONDO_BOTON, BORDE_PANEL);
    const int alto_texto = texto.measure(etiqueta).y;
    texto.draw_centered(etiqueta, boton.x + boton.ancho / 2,
                        boton.y + (boton.alto - alto_texto) / 2, COLOR_TEXTO);
}

void SettingsPanelView::draw(const SettingsPanel& panel, int ancho_vista, int alto_vista) {
    if (!panel.is_open()) {
        return;
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);

    // El juego sigue de fondo, oscurecido.
    renderer.SetDrawColor(0, 0, 0, 140);
    renderer.FillRect(SDL2pp::Rect(0, 0, ancho_vista, alto_vista));

    const PanelRect& caja = panel.get_panel();
    draw_box(caja, FONDO_PANEL, BORDE_PANEL);
    titulo.draw_centered("Configuración", caja.x + caja.ancho / 2, caja.y + 18, COLOR_TEXTO);

    draw_slider("Música", panel.get_music_slider(), panel.get_audio().get_music_volume());
    draw_slider("Sonido", panel.get_sound_slider(), panel.get_audio().get_sound_volume());

    const PanelRect& boton_codigo = panel.get_code_button();
    draw_button("Código Multiplayer", boton_codigo);
    if (panel.is_code_visible()) {
        texto.draw_centered(panel.get_code() + "  (copiado al portapapeles)",
                            caja.x + caja.ancho / 2, boton_codigo.y + boton_codigo.alto + 8,
                            COLOR_CODIGO);
    }

    draw_button("Controles", panel.get_controls_button());
    draw_button("Volver al juego", panel.get_resume_button());
    draw_button("Salir del juego", panel.get_quit_button());

    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}
