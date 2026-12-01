#ifndef CONTROLS_PANEL_H
#define CONTROLS_PANEL_H

#include <string>
#include <vector>

#include "../../settings/settings_panel.h"

// Una tecla (o acción del mouse, o comando) y lo que hace.
struct Control {
    std::string tecla;
    std::string accion;
};

// Un grupo de controles con un título ("Chat", "Ventanas"...).
struct ControlSection {
    std::string titulo;
    std::vector<Control> controles;
};

// Pantalla con todos los controles del juego, para que el jugador siempre sepa
// qué puede hacer. Se abre con el botón "Controles" del panel de configuración
// o con la tecla H, y se cierra con su botón Volver, ESC o H.
//
// Es solo la lógica (abrir, cerrar, dónde está el botón y qué dice), sin SDL,
// para poder testearla. La dibuja ControlsPanelView.
class ControlsPanel {
    bool abierto = false;
    PanelRect panel;
    PanelRect boton_volver;

public:
    static constexpr int ANCHO_PANEL = 560;
    static constexpr int ALTO_PANEL = 600;

    // El panel se centra en una vista de ancho_vista x alto_vista píxeles.
    ControlsPanel(int ancho_vista, int alto_vista);

    void open() { abierto = true; }
    void close() { abierto = false; }
    void toggle() { abierto = !abierto; }
    bool is_open() const { return abierto; }

    // Clic en (x, y): si fue en Volver, cierra la pantalla.
    void mouse_down(int x, int y);

    const PanelRect& get_panel() const { return panel; }
    const PanelRect& get_back_button() const { return boton_volver; }

    // Todos los controles del juego, agrupados. Si se agrega una tecla, va acá.
    static std::vector<ControlSection> controls();
};

#endif
