#include "world_map.h"

#include <algorithm>
#include <utility>

namespace {

// El nombre con que se marca un tipo de objeto, o "" si no es un punto de
// interés.
std::string name_of(ObjectType tipo) {
    switch (tipo) {
        case ObjectType::CABIN:
            return "Casa";
        case ObjectType::MARKET:
            return "Mercado";
        case ObjectType::COMMUNITY_CENTER:
            return "Centro comunitario";
        case ObjectType::MINE_ENTRANCE:
            return "Mina";
        default:
            return "";
    }
}

PointOfInterest point_of(const MapObject& objeto, std::string nombre) {
    const ObjectSize medida = object_size(objeto.type);
    return {std::move(nombre), objeto.x + medida.width / 2, objeto.y + medida.height / 2};
}

// La escala más grande con la que `ancho` x `alto` baldosas entran en el
// espacio (al menos 1 píxel por baldosa).
int scale_to_fit(int ancho_disponible, int alto_disponible, int ancho, int alto) {
    if (ancho <= 0 || alto <= 0) {
        return 1;
    }
    return std::max(1, std::min(ancho_disponible / ancho, alto_disponible / alto));
}

}  // namespace

WorldMapLayout layout_world_map(const PanelRect& disponible, const Zone& granja, const Zone& pueblo,
                                int separacion) {
    // Una al lado de la otra, o una arriba de la otra: la que deje las
    // baldosas más grandes (depende de la forma del mundo y de la pantalla).
    const int tam_al_lado = scale_to_fit(disponible.ancho - separacion, disponible.alto,
                                         granja.get_width() + pueblo.get_width(),
                                         std::max(granja.get_height(), pueblo.get_height()));
    const int tam_apiladas = scale_to_fit(disponible.ancho, disponible.alto - separacion,
                                          std::max(granja.get_width(), pueblo.get_width()),
                                          granja.get_height() + pueblo.get_height());
    const bool apiladas = tam_apiladas > tam_al_lado;
    const int tam = apiladas ? tam_apiladas : tam_al_lado;

    const int ancho_granja = granja.get_width() * tam;
    const int alto_granja = granja.get_height() * tam;
    const int ancho_pueblo = pueblo.get_width() * tam;
    const int alto_pueblo = pueblo.get_height() * tam;
    const int centro_x = disponible.x + disponible.ancho / 2;
    const int centro_y = disponible.y + disponible.alto / 2;

    if (apiladas) {
        // La granja arriba y el pueblo abajo, centrados a lo ancho.
        const int y0 = centro_y - (alto_granja + separacion + alto_pueblo) / 2;
        return {{{centro_x - ancho_granja / 2, y0, ancho_granja, alto_granja}, tam},
                {{centro_x - ancho_pueblo / 2, y0 + alto_granja + separacion, ancho_pueblo,
                  alto_pueblo},
                 tam}};
    }
    // La granja a la izquierda y el pueblo a la derecha, centrados a lo alto.
    const int x0 = centro_x - (ancho_granja + separacion + ancho_pueblo) / 2;
    return {{{x0, centro_y - alto_granja / 2, ancho_granja, alto_granja}, tam},
            {{x0 + ancho_granja + separacion, centro_y - alto_pueblo / 2, ancho_pueblo,
              alto_pueblo},
             tam}};
}

ZoneLayout layout_single_zone(const PanelRect& disponible, const Zone& zona) {
    const int tam =
            scale_to_fit(disponible.ancho, disponible.alto, zona.get_width(), zona.get_height());
    const int ancho = zona.get_width() * tam;
    const int alto = zona.get_height() * tam;
    return {{disponible.x + (disponible.ancho - ancho) / 2,
             disponible.y + (disponible.alto - alto) / 2, ancho, alto},
            tam};
}

std::vector<PointOfInterest> points_of_interest(const Zone& zona) {
    std::vector<PointOfInterest> puntos;
    for (const MapObject& objeto: zona.get_objects()) {
        std::string nombre = name_of(objeto.type);
        if (!nombre.empty()) {
            puntos.push_back(point_of(objeto, std::move(nombre)));
        }
    }
    return puntos;
}

std::optional<PointOfInterest> mine_entrance(const Zone& zona) {
    const std::optional<MapObject> entrada = zona.find_object(ObjectType::MINE_ENTRANCE);
    if (!entrada) {
        return std::nullopt;
    }
    return point_of(*entrada, name_of(ObjectType::MINE_ENTRANCE));
}

std::optional<PointOfInterest> cabin_location(const Zone& zona) {
    const std::optional<MapObject> cabana = zona.find_object(ObjectType::CABIN);
    if (!cabana) {
        return std::nullopt;
    }
    return point_of(*cabana, name_of(ObjectType::CABIN));
}
