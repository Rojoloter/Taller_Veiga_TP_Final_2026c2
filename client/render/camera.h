#ifndef CAMERA_H
#define CAMERA_H

#include <cstdint>

#include "../../common/messages/types.h"

// Punto en píxeles de la pantalla (de la vista lógica de la ventana).
struct ScreenPoint {
    int x;
    int y;
};

// Rango de baldosas visibles, con los extremos incluidos. Si no se ve ninguna
// baldosa, `primera_x > ultima_x` (o lo mismo en y).
struct TileRange {
    int primera_x;
    int primera_y;
    int ultima_x;
    int ultima_y;
};

// Qué parte del mundo se ve en la ventana. No usa SDL: solo hace cuentas, así
// se puede testear.
//
// Sigue a un jugador manteniéndolo en el centro de la vista, pero sin mostrar
// lo que está fuera de la zona: cerca de los bordes se frena y el jugador deja
// de estar centrado. Si la zona es más chica que la vista, la centra.
class Camera {
    int ancho_vista;  // En píxeles.
    int alto_vista;
    int tam_baldosa;  // Píxeles que ocupa una baldosa en pantalla.
    // Esquina superior izquierda de la vista, en píxeles del mundo. Es negativa
    // cuando la zona es más chica que la vista (para centrarla).
    int x = 0;
    int y = 0;

    // Calcula la posición de la vista en un eje, para seguir al objeto cuya
    // esquina está en el píxel del mundo `pixel`.
    int follow_axis(int pixel, int baldosas_zona, int tam_vista) const;

public:
    Camera(int ancho_vista, int alto_vista, int tam_baldosa);

    // Ubica la vista para seguir a la baldosa `objetivo`, dentro de una zona de
    // `ancho_zona` x `alto_zona` baldosas.
    void follow(const Position& objetivo, uint16_t ancho_zona, uint16_t alto_zona);

    // Igual que follow, pero el objetivo es un objeto del tamaño de una baldosa
    // con la esquina en el píxel del mundo (`mundo_x`, `mundo_y`). Sirve para
    // seguir a un jugador que está a mitad de camino entre dos baldosas.
    void follow_point(int mundo_x, int mundo_y, uint16_t ancho_zona, uint16_t alto_zona);

    // Píxel de la pantalla donde va la esquina superior izquierda de una baldosa.
    ScreenPoint to_screen(int baldosa_x, int baldosa_y) const;

    // Píxel de la pantalla que corresponde a un píxel del mundo.
    ScreenPoint world_to_screen(int mundo_x, int mundo_y) const;

    // La baldosa que se ve en ese píxel de la pantalla. Puede quedar fuera de
    // la zona (por ejemplo, en el margen de una zona más chica que la vista).
    Position to_tile(int pantalla_x, int pantalla_y) const;

    // Baldosas de la zona que entran (aunque sea en parte) en la vista.
    TileRange visible_tiles(uint16_t ancho_zona, uint16_t alto_zona) const;

    int get_tile_size() const { return tam_baldosa; }
};

#endif
