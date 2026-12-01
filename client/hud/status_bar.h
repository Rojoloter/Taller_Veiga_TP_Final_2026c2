#ifndef STATUS_BAR_H
#define STATUS_BAR_H

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "../../common/messages/mine_events.h"
#include "../../common/messages/player_events.h"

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

// Qué le pasa al jugador debilitado, una línea por cada cosa, para mostrar
// debajo de las barras: el color naranja solo no dice qué significa. Vacío si
// está bien, si todavía no llegó el estado, o si está inconsciente (eso lo
// muestra el cartel de pantalla completa).
inline std::vector<std::string> weakness_notes(const PlayerStatusEvent& estado) {
    std::vector<std::string> avisos;
    if (estado.health == 0 || estado.energy == 0) {
        return avisos;
    }
    if (is_low(estado.health, estado.max_health, LOW_HEALTH_PERCENT)) {
        avisos.emplace_back("Herido: mitad de daño y de golpe de pico");
        avisos.emplace_back("Herido: las demás acciones cansan el doble");
    }
    if (is_low(estado.energy, estado.max_energy, LOW_ENERGY_PERCENT)) {
        avisos.emplace_back("Agotado: caminás a mitad de velocidad");
    }
    return avisos;
}

// Por qué se desmayó el jugador (vida o energía en 0), para el cartel.
inline std::string fainted_reason(const PlayerStatusEvent& estado) {
    return estado.health == 0 ? "Te quedaste sin vida." : "Te quedaste sin energía.";
}

// Si un enemigo muestra su barra de vida: vivo, herido (sano no, para no llenar
// la pantalla de barras) y que se pueda matar (la calavera no).
inline bool shows_enemy_health(const EnemyInfo& enemigo) {
    return enemigo.alive && enemigo.type != EnemyType::SKULL && enemigo.max_health > 0 &&
           enemigo.health < enemigo.max_health;
}

// El color de la barra de vida de un enemigo: verde, amarillo cuando le queda
// la mitad o menos, rojo con un cuarto o menos.
struct BarColor {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};
inline BarColor enemy_health_color(int vida, int maxima) {
    if (is_low(vida, maxima, 25)) {
        return {220, 60, 50};
    }
    if (is_low(vida, maxima, 50)) {
        return {235, 200, 60};
    }
    return {90, 200, 80};
}

}  // namespace status_bar

#endif
