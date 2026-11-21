#ifndef STATUS_BAR_H
#define STATUS_BAR_H

#include <algorithm>
#include <cstdint>
#include <string>

// Cuentas de las barras de vida y energía del HUD, y cómo se muestra el oro. Los valores los manda
// el server (PlayerStatusEvent): acá solo se calcula cómo mostrarlos.
namespace status_bar {

// Por debajo de estos porcentajes el jugador queda debilitado (enunciado): con
// la vida al 20% es la mitad de efectivo, y con la energía al 10% camina a la
// mitad de velocidad. La barra cambia de color para avisarlo.
constexpr int LOW_HEALTH_PERCENT = 20;
constexpr int LOW_ENERGY_PERCENT = 10;

// Píxeles llenos de una barra de `ancho` píxeles para `valor` sobre `maximo`.
// Sin máximo (todavía no llegó el estado del server) la barra queda vacía.
inline int fill_width(int valor, int maximo, int ancho) {
    if (maximo <= 0 || ancho <= 0) {
        return 0;
    }
    return ancho * std::clamp(valor, 0, maximo) / maximo;
}

// True si `valor` está en el `porcentaje` del máximo o por debajo.
inline bool is_low(int valor, int maximo, int porcentaje) {
    return maximo > 0 && valor * 100 <= maximo * porcentaje;
}

// El oro con separador de miles, para que se lea de un vistazo: "1.500",
// "10.000" (el set de dinero del centro comunitario pide 10.000).
inline std::string format_gold(uint32_t oro) {
    std::string digitos = std::to_string(oro);
    for (int i = static_cast<int>(digitos.size()) - 3; i > 0; i -= 3) {
        digitos.insert(static_cast<size_t>(i), ".");
    }
    return digitos;
}

}  // namespace status_bar

#endif
