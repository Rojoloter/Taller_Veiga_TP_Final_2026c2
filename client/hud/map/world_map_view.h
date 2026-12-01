#ifndef WORLD_MAP_VIEW_H
#define WORLD_MAP_VIEW_H

#include <string>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../../../common/map/map.h"
#include "../../game/game_state.h"
#include "../../render/text_renderer.h"

#include "world_map.h"

// Dibuja el mapa general encima del juego: la granja y el pueblo en miniatura
// (cada baldosa del color de su suelo, los objetos con su silueta), los puntos
// de interés con su nombre y los jugadores en tiempo real. Los que están en la
// mina se marcan en su entrada, con el nivel.
class WorldMapView {
    static constexpr int TAM_TITULO = 20;
    static constexpr int TAM_TEXTO = 12;

    SDL2pp::Renderer& renderer;
    TextRenderer titulo;
    TextRenderer texto;

    void draw_zone(const Zone& zona, const ZoneLayout& lugar, const std::string& nombre);
    void draw_points_of_interest(const Zone& zona, const ZoneLayout& lugar);
    // Las vacas y gallinas, como puntos en la granja.
    void draw_animals(const GameState& partida, const ZoneLayout& granja);
    // Los jugadores que están en `zona_dibujada` (y los de la mina, si la
    // entrada está en esta zona).
    void draw_players(const GameState& partida, ZoneKind zona_dibujada, const Zone& zona,
                      const ZoneLayout& lugar);
    void draw_label(const std::string& linea, int centro_x, int y, const SDL_Color& color);

public:
    // SDL_ttf tiene que estar inicializado mientras viva (ver TextRenderer).
    explicit WorldMapView(SDL2pp::Renderer& renderer);

    // Dibuja el mapa si está abierto.
    void draw(const WorldMap& mapa, const GameState& partida, int ancho_vista, int alto_vista);

    WorldMapView(const WorldMapView&) = delete;
    WorldMapView& operator=(const WorldMapView&) = delete;
};

#endif
