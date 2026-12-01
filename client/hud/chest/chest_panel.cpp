#include "chest_panel.h"

namespace {

constexpr int FILAS = static_cast<int>(CHEST_SLOTS) / ChestPanel::COLUMNAS;
constexpr int ANCHO_GRILLA = ChestPanel::COLUMNAS * ChestPanel::TAM_SLOT +
                             (ChestPanel::COLUMNAS - 1) * ChestPanel::SEPARACION;
constexpr int ALTO_GRILLA = FILAS * ChestPanel::TAM_SLOT + (FILAS - 1) * ChestPanel::SEPARACION;
constexpr int ANCHO_PANEL = ANCHO_GRILLA + 2 * ChestPanel::PADDING;
constexpr int ALTO_PANEL = ChestPanel::ALTO_TITULO + ALTO_GRILLA + 2 * ChestPanel::PADDING;
constexpr int SEPARACION_BARRA = 8;  // Entre el panel y la barra de inventario.
constexpr int TAM_CERRAR = 18;

}  // namespace

ChestPanel::ChestPanel(int ancho_vista, int y_barra):
        panel{(ancho_vista - ANCHO_PANEL) / 2, y_barra - SEPARACION_BARRA - ALTO_PANEL, ANCHO_PANEL,
              ALTO_PANEL},
        boton_cerrar{panel.x + panel.ancho - PADDING - TAM_CERRAR, panel.y + PADDING / 2,
                     TAM_CERRAR, TAM_CERRAR} {}

PanelRect ChestPanel::slot_rect(size_t index) const {
    const int fila = static_cast<int>(index) / COLUMNAS;
    const int columna = static_cast<int>(index) % COLUMNAS;
    return PanelRect{panel.x + PADDING + columna * (TAM_SLOT + SEPARACION),
                     panel.y + PADDING + ALTO_TITULO + fila * (TAM_SLOT + SEPARACION), TAM_SLOT,
                     TAM_SLOT};
}

std::optional<size_t> ChestPanel::slot_at(int x, int y) const {
    for (size_t i = 0; i < CHEST_SLOTS; ++i) {
        if (slot_rect(i).contains(x, y)) {
            return i;
        }
    }
    return std::nullopt;
}

bool ChestPanel::is_close_button(int x, int y) const { return boton_cerrar.contains(x, y); }
