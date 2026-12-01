#ifndef CHEST_PANEL_H
#define CHEST_PANEL_H

#include <cstddef>
#include <optional>

#include "../../../common/messages/types.h"
#include "../../settings/settings_panel.h"

// El panel del cofre abierto: sus 30 casilleros (3 filas de 10), justo arriba
// de la barra de inventario, y un botón para cerrarlo. Con el cofre abierto,
// un click en un casillero del cofre lo trae al inventario, y uno en la barra
// lo guarda en el cofre (lo decide GameLoop).
//
// Es solo la lógica (dónde está cada cosa), sin SDL, para poder testearla. Lo
// dibuja ChestPanelView; cuándo se muestra lo dice el GameState (get_open_chest).
class ChestPanel {
    PanelRect panel;
    PanelRect boton_cerrar;

public:
    static constexpr int COLUMNAS = 10;
    static constexpr int TAM_SLOT = 36;
    static constexpr int SEPARACION = 4;
    static constexpr int PADDING = 10;
    static constexpr int ALTO_TITULO = 22;

    // Centrado en una vista de `ancho_vista` píxeles, con su borde de abajo un
    // poco arriba de `y_barra` (donde empieza la barra de inventario).
    ChestPanel(int ancho_vista, int y_barra);

    // El casillero del cofre en ese punto, o nullopt si no hay ninguno.
    std::optional<size_t> slot_at(int x, int y) const;
    PanelRect slot_rect(size_t index) const;

    bool is_close_button(int x, int y) const;
    // Si el punto cae sobre el panel (para que el click no siga al mundo).
    bool contains(int x, int y) const { return panel.contains(x, y); }

    const PanelRect& get_panel() const { return panel; }
    const PanelRect& get_close_button() const { return boton_cerrar; }
};

#endif
