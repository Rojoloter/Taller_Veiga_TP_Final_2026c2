#include "world_map_view.h"

#include <map>

#include "../../../common/messages/world_events.h"

namespace {

constexpr int MARGEN = 20;   // Del panel al borde de la pantalla.
constexpr int PADDING = 16;  // Del contenido al borde del panel.
constexpr int ALTO_TITULO = 34;
constexpr int ALTO_NOMBRE_ZONA = 18;
constexpr int SEPARACION_ZONAS = 24;
constexpr int TAM_JUGADOR = 8;

const SDL_Color COLOR_TEXTO{74, 44, 20, 255};
const SDL_Color COLOR_ETIQUETA{255, 250, 235, 255};
const SDL_Color COLOR_SOMBRA{0, 0, 0, 255};
const SDL_Color FONDO_PANEL{246, 231, 193, 245};
const SDL_Color BORDE{139, 90, 43, 255};
const SDL_Color COLOR_YO{255, 214, 40, 255};
const SDL_Color COLOR_OTROS{90, 170, 255, 255};

SDL_Color color_of(GroundType suelo) {
    switch (suelo) {
        case GroundType::GRASS:
            return {106, 168, 79, 255};
        case GroundType::DIRT:
            return {176, 132, 84, 255};
        case GroundType::STONE:
            return {150, 150, 150, 255};
        case GroundType::PATH:
            return {214, 190, 140, 255};
        case GroundType::WATER:
            return {66, 135, 220, 255};
        case GroundType::WALL:
            return {70, 60, 55, 255};
    }
    return {106, 168, 79, 255};
}

SDL_Color color_of(ObjectType objeto) {
    switch (objeto) {
        case ObjectType::CABIN:
        case ObjectType::MARKET:
        case ObjectType::COMMUNITY_CENTER:
            return {150, 90, 50, 255};  // Edificios.
        case ObjectType::TREE:
            return {40, 100, 40, 255};
        case ObjectType::ROCK:
            return {110, 110, 110, 255};
        case ObjectType::PIERRE:
        case ObjectType::MARNIE:
        case ObjectType::CLINT:
        case ObjectType::ROBIN:
            return {240, 200, 80, 255};  // Comerciantes.
        default:
            return {255, 220, 120, 255};  // Salidas, entrada a la mina...
    }
}

void fill(SDL2pp::Renderer& renderer, const SDL2pp::Rect& rect, const SDL_Color& color) {
    renderer.SetDrawColor(color.r, color.g, color.b, color.a);
    renderer.FillRect(rect);
}

}  // namespace

WorldMapView::WorldMapView(SDL2pp::Renderer& renderer):
        renderer(renderer), titulo(renderer, TAM_TITULO), texto(renderer, TAM_TEXTO) {}

void WorldMapView::draw(const WorldMap& mapa, const GameState& partida, int ancho_vista,
                        int alto_vista) {
    if (!mapa.is_open()) {
        return;
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    fill(renderer, SDL2pp::Rect(0, 0, ancho_vista, alto_vista), {0, 0, 0, 150});

    const SDL2pp::Rect panel(MARGEN, MARGEN, ancho_vista - 2 * MARGEN, alto_vista - 2 * MARGEN);
    fill(renderer, panel, FONDO_PANEL);
    renderer.SetDrawColor(BORDE.r, BORDE.g, BORDE.b, BORDE.a);
    for (int i = 0; i < 4; ++i) {  // Borde grueso, como el marco de madera del lobby.
        renderer.DrawRect(SDL2pp::Rect(panel.x + i, panel.y + i, panel.w - 2 * i, panel.h - 2 * i));
    }
    titulo.draw_centered("Mapa", panel.x + panel.w / 2, panel.y + PADDING, COLOR_TEXTO);
    texto.draw_centered("M o ESC para cerrar", panel.x + panel.w / 2,
                        panel.y + panel.h - PADDING - texto.measure("M").y, COLOR_TEXTO);

    const PanelRect disponible{
            panel.x + PADDING, panel.y + PADDING + ALTO_TITULO + ALTO_NOMBRE_ZONA,
            panel.w - 2 * PADDING, panel.h - 2 * PADDING - ALTO_TITULO - ALTO_NOMBRE_ZONA - 20};

    if (const auto& mundo = partida.get_world_map()) {
        const WorldMapLayout lugares =
                layout_world_map(disponible, mundo->farm, mundo->town, SEPARACION_ZONAS);
        draw_zone(mundo->farm, lugares.granja, "Granja");
        draw_zone(mundo->town, lugares.pueblo, "Pueblo");
        draw_animals(partida, lugares.granja);
        draw_players(partida, ZoneKind::FARM, mundo->farm, lugares.granja);
        draw_players(partida, ZoneKind::TOWN, mundo->town, lugares.pueblo);
    } else if (const auto mia = partida.get_my_zone()) {
        // Sin el mapa general (un server que no lo manda): la zona donde estoy.
        const Zone& zona = partida.get_zone();
        const ZoneLayout lugar = layout_single_zone(disponible, zona);
        draw_zone(zona, lugar, "");
        draw_players(partida, mia->kind, zona, lugar);
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}

void WorldMapView::draw_zone(const Zone& zona, const ZoneLayout& lugar, const std::string& nombre) {
    const int tam = lugar.tam_baldosa;
    for (int y = 0; y < zona.get_height(); ++y) {
        for (int x = 0; x < zona.get_width(); ++x) {
            const GroundType suelo =
                    zona.get_ground(static_cast<int16_t>(x), static_cast<int16_t>(y));
            fill(renderer, SDL2pp::Rect(lugar.screen_x(x), lugar.screen_y(y), tam, tam),
                 color_of(suelo));
        }
    }
    for (const MapObject& objeto: zona.get_objects()) {
        const ObjectSize medida = object_size(objeto.type);
        fill(renderer,
             SDL2pp::Rect(lugar.screen_x(objeto.x), lugar.screen_y(objeto.y), medida.width * tam,
                          medida.height * tam),
             color_of(objeto.type));
    }
    renderer.SetDrawColor(BORDE.r, BORDE.g, BORDE.b, BORDE.a);
    renderer.DrawRect(SDL2pp::Rect(lugar.area.x - 1, lugar.area.y - 1, lugar.area.ancho + 2,
                                   lugar.area.alto + 2));
    if (!nombre.empty()) {
        texto.draw_centered(nombre, lugar.area.x + lugar.area.ancho / 2,
                            lugar.area.y - ALTO_NOMBRE_ZONA, COLOR_TEXTO);
    }
    draw_points_of_interest(zona, lugar);
}

void WorldMapView::draw_points_of_interest(const Zone& zona, const ZoneLayout& lugar) {
    for (const PointOfInterest& punto: points_of_interest(zona)) {
        const int x = lugar.screen_x(punto.baldosa_x) + lugar.tam_baldosa / 2;
        const int y = lugar.screen_y(punto.baldosa_y) + lugar.tam_baldosa / 2;
        // Un marcador (rombo hecho con un cuadrado y su borde) y el nombre arriba.
        fill(renderer, SDL2pp::Rect(x - 4, y - 4, 8, 8), {220, 60, 50, 255});
        renderer.SetDrawColor(255, 255, 255, 255);
        renderer.DrawRect(SDL2pp::Rect(x - 4, y - 4, 8, 8));
        draw_label(punto.nombre, x, y - 6 - texto.measure("A").y, COLOR_ETIQUETA);
    }
}

void WorldMapView::draw_animals(const GameState& partida, const ZoneLayout& granja) {
    constexpr int TAM_ANIMAL = 4;
    for (const AnimalInfo& animal: partida.get_animals()) {
        const SDL_Color color = animal.kind == AnimalKind::COW ? SDL_Color{245, 240, 230, 255} :
                                                                 SDL_Color{220, 70, 50, 255};
        const int x = granja.screen_x(animal.pos.x) + granja.tam_baldosa / 2;
        const int y = granja.screen_y(animal.pos.y) + granja.tam_baldosa / 2;
        fill(renderer,
             SDL2pp::Rect(x - TAM_ANIMAL / 2 - 1, y - TAM_ANIMAL / 2 - 1, TAM_ANIMAL + 2,
                          TAM_ANIMAL + 2),
             {60, 40, 25, 255});
        fill(renderer, SDL2pp::Rect(x - TAM_ANIMAL / 2, y - TAM_ANIMAL / 2, TAM_ANIMAL, TAM_ANIMAL),
             color);
    }
}

void WorldMapView::draw_players(const GameState& partida, ZoneKind zona_dibujada, const Zone& zona,
                                const ZoneLayout& lugar) {
    const std::optional<PointOfInterest> mina = mine_entrance(zona);
    // Los que están dentro de la cabaña se marcan sobre la casa.
    const std::optional<PointOfInterest> casa = cabin_location(zona);
    // Cuántos jugadores hay en cada nivel de la mina (se anotan en la entrada).
    std::map<int, int> en_la_mina;

    for (const auto& [id, pos]: partida.get_players()) {
        const std::optional<ZoneId> donde = partida.get_player_zone(id);
        if (!donde) {
            continue;
        }
        int baldosa_x = pos.x;
        int baldosa_y = pos.y;
        if (donde->kind == ZoneKind::CAVE && mina) {
            baldosa_x = mina->baldosa_x;
            baldosa_y = mina->baldosa_y;
            ++en_la_mina[donde->level + 1];
        } else if (donde->kind == ZoneKind::CABIN && casa) {
            baldosa_x = casa->baldosa_x;
            baldosa_y = casa->baldosa_y;
        } else if (donde->kind != zona_dibujada) {
            continue;
        }
        const bool soy_yo = id == partida.get_my_id();
        const int x = lugar.screen_x(baldosa_x) + lugar.tam_baldosa / 2;
        const int y = lugar.screen_y(baldosa_y) + lugar.tam_baldosa / 2;
        fill(renderer,
             SDL2pp::Rect(x - TAM_JUGADOR / 2 - 1, y - TAM_JUGADOR / 2 - 1, TAM_JUGADOR + 2,
                          TAM_JUGADOR + 2),
             {0, 0, 0, 255});
        fill(renderer,
             SDL2pp::Rect(x - TAM_JUGADOR / 2, y - TAM_JUGADOR / 2, TAM_JUGADOR, TAM_JUGADOR),
             soy_yo ? COLOR_YO : COLOR_OTROS);
        if (soy_yo) {
            draw_label("Vos", x, y + TAM_JUGADOR / 2 + 1, COLOR_YO);
        }
    }

    if (mina) {
        int y = lugar.screen_y(mina->baldosa_y) + lugar.tam_baldosa + TAM_JUGADOR + 14;
        for (const auto& [nivel, cantidad]: en_la_mina) {
            draw_label(std::to_string(cantidad) + " en el nivel " + std::to_string(nivel),
                       lugar.screen_x(mina->baldosa_x), y, COLOR_ETIQUETA);
            y += texto.measure("A").y;
        }
    }
}

void WorldMapView::draw_label(const std::string& linea, int centro_x, int y,
                              const SDL_Color& color) {
    texto.draw_centered(linea, centro_x + 1, y + 1, COLOR_SOMBRA);
    texto.draw_centered(linea, centro_x, y, color);
}
