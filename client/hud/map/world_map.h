#ifndef WORLD_MAP_H
#define WORLD_MAP_H

#include <optional>
#include <string>
#include <vector>

#include "../../../common/map/map.h"
#include "../../settings/settings_panel.h"

// El mapa general del juego (tecla M): la granja y el pueblo enteros, con los
// puntos de interés y dónde está cada jugador.
//
// Es solo la lógica (abrir y cerrar, cómo se acomodan las zonas y qué se
// marca), sin SDL, para poder testearla. Lo dibuja WorldMapView. No depende de
// ningún mundo en particular: todo sale de las zonas que manda el server.
class WorldMap {
    bool abierto = false;

public:
    void toggle() { abierto = !abierto; }
    void close() { abierto = false; }
    bool is_open() const { return abierto; }
};

// Dónde se dibuja una zona en el mapa: el rectángulo en pantalla y cuántos
// píxeles ocupa cada baldosa.
struct ZoneLayout {
    PanelRect area;
    int tam_baldosa;

    // Esquina en pantalla de la baldosa (x, y).
    int screen_x(int baldosa_x) const { return area.x + baldosa_x * tam_baldosa; }
    int screen_y(int baldosa_y) const { return area.y + baldosa_y * tam_baldosa; }
};

struct WorldMapLayout {
    ZoneLayout granja;
    ZoneLayout pueblo;
};

// Acomoda la granja y el pueblo en `disponible`, con `separacion` píxeles entre
// las dos: una al lado de la otra (la granja a la izquierda) o una arriba de la
// otra (la granja arriba), la que deje las baldosas más grandes. Las dos usan la
// misma escala, así se ve cuál es más grande, y quedan centradas.
WorldMapLayout layout_world_map(const PanelRect& disponible, const Zone& granja, const Zone& pueblo,
                                int separacion);

// Una sola zona, lo más grande que entre y centrada (si no llegó el mapa
// general, se muestra la zona donde está el jugador).
ZoneLayout layout_single_zone(const PanelRect& disponible, const Zone& zona);

// Un lugar marcado con su nombre en el mapa.
struct PointOfInterest {
    std::string nombre;
    int baldosa_x;  // Centro del objeto.
    int baldosa_y;
};

// Los puntos de interés de una zona (la casa, el mercado, el centro
// comunitario y la entrada a la mina), según el tipo de cada objeto.
std::vector<PointOfInterest> points_of_interest(const Zone& zona);

// Dónde está la entrada a la mina en una zona (para marcar ahí a los
// jugadores que están adentro), o nullopt si no tiene.
std::optional<PointOfInterest> mine_entrance(const Zone& zona);

// Dónde está la cabaña en una zona (para marcar ahí a los jugadores que están
// adentro, como con la mina), o nullopt si no tiene.
std::optional<PointOfInterest> cabin_location(const Zone& zona);

#endif
