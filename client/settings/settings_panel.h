#ifndef SETTINGS_PANEL_H
#define SETTINGS_PANEL_H

#include <string>

#include "audio_settings.h"

// Rectángulo en píxeles de la vista lógica de la ventana.
struct PanelRect {
    int x;
    int y;
    int ancho;
    int alto;

    bool contains(int px, int py) const;
};

// Lo que el loop del juego tiene que hacer después de un clic o un arrastre
// en el panel.
enum class PanelAction {
    NONE,
    VOLUME_CHANGED,  // Aplicar los volúmenes nuevos.
    COPY_CODE,       // Copiar el código de invitación al portapapeles.
    SHOW_CONTROLS,   // Mostrar la pantalla de controles.
    QUIT,            // Salir del juego.
};

// Panel de configuración que se abre con ESC durante la partida: volumen de
// música y de sonido, el código multiplayer, los controles, volver al juego y
// salir.
//
// Es solo la lógica (dónde está cada control y qué pasa al tocarlo), sin SDL,
// para poder testearla. Lo dibuja SettingsPanelView.
class SettingsPanel {
    // Qué slider se está arrastrando con el mouse, si hay alguno.
    enum class Slider { NONE, MUSIC, SOUND };

    AudioSettings& audio;
    std::string codigo;
    bool abierto = false;
    bool codigo_visible = false;
    Slider arrastrando = Slider::NONE;

    PanelRect panel;
    PanelRect slider_musica;
    PanelRect slider_sonido;
    PanelRect boton_codigo;
    PanelRect boton_controles;
    PanelRect boton_volver;
    PanelRect boton_salir;

    // Mueve el slider que se está arrastrando a la posición x del mouse.
    void drag_to(int x);

public:
    static constexpr int ANCHO_PANEL = 360;
    static constexpr int ALTO_PANEL = 364;

    // El panel se centra en una vista de ancho_vista x alto_vista píxeles.
    // `codigo` es el código de invitación de la partida.
    SettingsPanel(int ancho_vista, int alto_vista, AudioSettings& audio, const std::string& codigo);

    // Abre el panel si está cerrado, y lo cierra si está abierto (tecla ESC).
    void toggle();
    void close();
    bool is_open() const { return abierto; }

    // Botón izquierdo del mouse apretado, soltado, o mouse movido, en (x, y).
    PanelAction mouse_down(int x, int y);
    PanelAction mouse_move(int x, int y);
    void mouse_up();

    // --- Para dibujar el panel ---
    const PanelRect& get_panel() const { return panel; }
    const PanelRect& get_music_slider() const { return slider_musica; }
    const PanelRect& get_sound_slider() const { return slider_sonido; }
    const PanelRect& get_code_button() const { return boton_codigo; }
    const PanelRect& get_controls_button() const { return boton_controles; }
    const PanelRect& get_resume_button() const { return boton_volver; }
    const PanelRect& get_quit_button() const { return boton_salir; }
    const AudioSettings& get_audio() const { return audio; }
    const std::string& get_code() const { return codigo; }
    bool is_code_visible() const { return codigo_visible; }
};

#endif
