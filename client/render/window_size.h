#ifndef WINDOW_SIZE_H
#define WINDOW_SIZE_H

#include <algorithm>

// Qué tan grande se abre la ventana del juego. El juego se dibuja siempre en el
// mismo tamaño (GameView::ANCHO x ALTO) y SDL lo estira a la ventana: una
// ventana más grande muestra todo más grande, no más mundo.
namespace window_size {

constexpr int PORCENTAJE_DE_PANTALLA = 90;

// Lado de la ventana (cuadrada) para una pantalla con ese espacio libre: el
// PORCENTAJE_DE_PANTALLA del lado más corto, y nunca menos que `minimo`.
inline int initial_side(int ancho_pantalla, int alto_pantalla, int minimo) {
    const int lado = std::min(ancho_pantalla, alto_pantalla) * PORCENTAJE_DE_PANTALLA / 100;
    return std::max(lado, minimo);
}

}  // namespace window_size

#endif
