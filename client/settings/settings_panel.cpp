#include "settings_panel.h"

namespace {

// Distribución de los controles dentro del panel (en píxeles, relativos a su
// esquina superior izquierda).
constexpr int MARGEN = 24;
constexpr int X_SLIDER = 120;
constexpr int ANCHO_SLIDER = 170;
constexpr int ALTO_SLIDER = 16;
constexpr int Y_SLIDER_MUSICA = 72;
constexpr int Y_SLIDER_SONIDO = 112;
constexpr int ALTO_BOTON = 36;
constexpr int ANCHO_BOTON = SettingsPanel::ANCHO_PANEL - 2 * MARGEN;
constexpr int Y_BOTON_CODIGO = 150;
constexpr int Y_BOTON_CONTROLES = 222;  // Debajo del código, que se muestra en 194.
constexpr int Y_BOTON_VOLVER = 266;
constexpr int Y_BOTON_SALIR = 310;

}  // namespace

bool PanelRect::contains(int px, int py) const {
    return px >= x && px < x + ancho && py >= y && py < y + alto;
}

SettingsPanel::SettingsPanel(int ancho_vista, int alto_vista, AudioSettings& audio,
                             const std::string& codigo):
        audio(audio),
        codigo(codigo),
        panel{(ancho_vista - ANCHO_PANEL) / 2, (alto_vista - ALTO_PANEL) / 2, ANCHO_PANEL,
              ALTO_PANEL},
        slider_musica{panel.x + X_SLIDER, panel.y + Y_SLIDER_MUSICA, ANCHO_SLIDER, ALTO_SLIDER},
        slider_sonido{panel.x + X_SLIDER, panel.y + Y_SLIDER_SONIDO, ANCHO_SLIDER, ALTO_SLIDER},
        boton_codigo{panel.x + MARGEN, panel.y + Y_BOTON_CODIGO, ANCHO_BOTON, ALTO_BOTON},
        boton_controles{panel.x + MARGEN, panel.y + Y_BOTON_CONTROLES, ANCHO_BOTON, ALTO_BOTON},
        boton_volver{panel.x + MARGEN, panel.y + Y_BOTON_VOLVER, ANCHO_BOTON, ALTO_BOTON},
        boton_salir{panel.x + MARGEN, panel.y + Y_BOTON_SALIR, ANCHO_BOTON, ALTO_BOTON} {}

void SettingsPanel::toggle() {
    if (abierto) {
        close();
    } else {
        abierto = true;
    }
}

void SettingsPanel::close() {
    abierto = false;
    arrastrando = Slider::NONE;
}

void SettingsPanel::drag_to(int x) {
    const PanelRect& slider = arrastrando == Slider::MUSIC ? slider_musica : slider_sonido;
    // set_*_volume recorta el valor, así que arrastrar más allá de los
    // extremos deja el volumen en 0 o en el máximo.
    const int volumen = (x - slider.x) * AudioSettings::VOLUMEN_MAXIMO / slider.ancho;
    if (arrastrando == Slider::MUSIC) {
        audio.set_music_volume(volumen);
    } else {
        audio.set_sound_volume(volumen);
    }
}

PanelAction SettingsPanel::mouse_down(int x, int y) {
    if (!abierto) {
        return PanelAction::NONE;
    }
    if (slider_musica.contains(x, y) || slider_sonido.contains(x, y)) {
        arrastrando = slider_musica.contains(x, y) ? Slider::MUSIC : Slider::SOUND;
        drag_to(x);
        return PanelAction::VOLUME_CHANGED;
    }
    if (boton_codigo.contains(x, y)) {
        codigo_visible = true;
        return PanelAction::COPY_CODE;
    }
    if (boton_controles.contains(x, y)) {
        close();  // La pantalla de controles se muestra en su lugar.
        return PanelAction::SHOW_CONTROLS;
    }
    if (boton_volver.contains(x, y)) {
        close();
        return PanelAction::NONE;
    }
    if (boton_salir.contains(x, y)) {
        return PanelAction::QUIT;
    }
    return PanelAction::NONE;
}

PanelAction SettingsPanel::mouse_move(int x, int /*y*/) {
    if (!abierto || arrastrando == Slider::NONE) {
        return PanelAction::NONE;
    }
    drag_to(x);
    return PanelAction::VOLUME_CHANGED;
}

void SettingsPanel::mouse_up() { arrastrando = Slider::NONE; }
