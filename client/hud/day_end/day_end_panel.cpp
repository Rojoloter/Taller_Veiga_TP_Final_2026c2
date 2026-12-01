#include "day_end_panel.h"

namespace {

constexpr int ANCHO_BOTON = 120;
constexpr int ALTO_BOTON = 36;
constexpr int Y_BOTON = 128;  // Relativo a la esquina superior del cartel.

}  // namespace

DayEndPanel::DayEndPanel(int ancho_vista, int alto_vista):
        panel{(ancho_vista - ANCHO_PANEL) / 2, (alto_vista - ALTO_PANEL) / 2, ANCHO_PANEL,
              ALTO_PANEL},
        boton_ok{panel.x + (ANCHO_PANEL - ANCHO_BOTON) / 2, panel.y + Y_BOTON, ANCHO_BOTON,
                 ALTO_BOTON} {}

bool DayEndPanel::is_ok_button(int x, int y) const { return boton_ok.contains(x, y); }

std::string DayEndPanel::title(int dia) { return "Terminó el día " + std::to_string(dia); }

std::string DayEndPanel::reason_text(DayEndReason motivo) {
    switch (motivo) {
        case DayEndReason::CLOCK:
            return "Son las 2:00 AM: hora de descansar.";
        case DayEndReason::ALL_UNCONSCIOUS:
            return "Todos los jugadores quedaron inconscientes.";
    }
    return "";
}
