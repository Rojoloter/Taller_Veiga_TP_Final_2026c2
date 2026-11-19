#include "camera.h"

#include <algorithm>

Camera::Camera(int ancho_vista, int alto_vista, int tam_baldosa):
        ancho_vista(ancho_vista), alto_vista(alto_vista), tam_baldosa(tam_baldosa) {}

int Camera::follow_axis(int pixel, int baldosas_zona, int tam_vista) const {
    const int tam_zona = baldosas_zona * tam_baldosa;
    if (tam_zona <= tam_vista) {
        // La zona entra entera: se centra (queda margen a los costados).
        return -(tam_vista - tam_zona) / 2;
    }
    // Centro del objetivo en el centro de la vista, sin salirse de la zona.
    const int centrada = pixel + tam_baldosa / 2 - tam_vista / 2;
    return std::clamp(centrada, 0, tam_zona - tam_vista);
}

void Camera::follow(const Position& objetivo, uint16_t ancho_zona, uint16_t alto_zona) {
    follow_point(objetivo.x * tam_baldosa, objetivo.y * tam_baldosa, ancho_zona, alto_zona);
}

void Camera::follow_point(int mundo_x, int mundo_y, uint16_t ancho_zona, uint16_t alto_zona) {
    x = follow_axis(mundo_x, ancho_zona, ancho_vista);
    y = follow_axis(mundo_y, alto_zona, alto_vista);
}

ScreenPoint Camera::to_screen(int baldosa_x, int baldosa_y) const {
    return world_to_screen(baldosa_x * tam_baldosa, baldosa_y * tam_baldosa);
}

ScreenPoint Camera::world_to_screen(int mundo_x, int mundo_y) const {
    return ScreenPoint{mundo_x - x, mundo_y - y};
}

Position Camera::to_tile(int pantalla_x, int pantalla_y) const {
    // División hacia abajo: los píxeles a la izquierda de la zona (negativos)
    // tienen que dar la baldosa -1, no la 0.
    auto baldosa = [this](int pixel) {
        const int division = pixel / tam_baldosa;
        return static_cast<int16_t>(pixel % tam_baldosa < 0 ? division - 1 : division);
    };
    return Position{baldosa(pantalla_x + x), baldosa(pantalla_y + y)};
}

TileRange Camera::visible_tiles(uint16_t ancho_zona, uint16_t alto_zona) const {
    // Con x negativa (zona centrada) la división redondearía hacia 0: por eso
    // se recorta con max antes de dividir.
    return TileRange{
            std::max(x, 0) / tam_baldosa,
            std::max(y, 0) / tam_baldosa,
            std::min(static_cast<int>(ancho_zona) - 1, (x + ancho_vista - 1) / tam_baldosa),
            std::min(static_cast<int>(alto_zona) - 1, (y + alto_vista - 1) / tam_baldosa),
    };
}
