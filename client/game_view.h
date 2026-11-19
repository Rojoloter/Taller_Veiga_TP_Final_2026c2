#ifndef GAME_VIEW_H
#define GAME_VIEW_H

#include <cstddef>
#include <map>
#include <optional>
#include <string>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../common/message.h"
#include "day_end/day_end_panel.h"
#include "day_end/day_end_panel_view.h"
#include "settings/settings_panel.h"
#include "settings/settings_panel_view.h"

#include "camera.h"
#include "character_paint.h"
#include "game_state.h"
#include "map_renderer.h"
#include "text_renderer.h"
#include "texture_cache.h"
// Ventana SDL de la partida: dibuja el GameState.
class GameView {
    // Después de terminar un paso, el personaje sigue con la animación de
    // correr un ratito más: si el próximo paso llega un poco tarde (la red), no
    // parpadea entre correr y quieto mientras se mantiene la tecla.
    static constexpr Uint32 MARGEN_CORRER_MS = 100;
    static constexpr Uint32 FRAME_REPOSO_MS = 120;
    static constexpr Uint32 FRAME_CORRER_MS = 80;
    // Los sprites se agrandan para que el personaje ocupe una baldosa.
    static constexpr int ESCALA_PERSONAJE = 2;
    static constexpr int TAM_TEXTO_RELOJ = 16;
    static constexpr int TAM_TEXTO_SLOT = 10;
    static constexpr int TAM_TEXTO_ESTADO = 12;

    // Punto en píxeles del mundo (no de la pantalla).
    struct WorldPixel {
        int x;
        int y;
    };

    // Lo que hace falta recordar de cada jugador para animarlo: el server solo
    // manda la baldosa en la que está. Cuando cambia, el personaje se desliza
    // desde donde se lo estaba dibujando hasta la baldosa nueva.
    struct Pose {
        WorldPixel desde;
        Position hasta;
        Uint32 inicio_paso;
        bool espejado;
    };

    SDL2pp::SDL sdl;
    SDL2pp::SDLTTF ttf;  // Para los textos; tiene que vivir más que las fuentes.
    SDL2pp::Window window;
    SDL2pp::Renderer renderer;
    CharacterPainter pintor;
    Camera camara;
    MapRenderer mapa;
    SettingsPanelView vista_panel;
    DayEndPanelView vista_fin_dia;
    // Textos del HUD, con la misma fuente que el panel de configuración.
    TextRenderer texto_reloj;
    TextRenderer texto_slot;    // Más chico: número y cantidad de cada slot.
    TextRenderer texto_estado;  // Vida y energía.
    std::map<PlayerId, Pose> poses;
    // Íconos de los objetos del inventario, cargados la primera vez que aparecen.
    TextureCache texturas;

    // HUD: reloj, oscurecimiento de la noche e inventario.
    void draw_night(const GameState& partida);
    void draw_clock(const GameState& partida);
    // Vida y energía de mi jugador, arriba a la derecha.
    void draw_status(const GameState& partida);
    // Una fila del panel de estado: nombre, barra y "valor/máximo".
    void draw_status_row(const std::string& nombre, int valor, int maximo, int y,
                         const SDL_Color& color, bool baja);
    void draw_hotbar(const GameState& partida);
    void draw_item(const InventorySlot& slot, const SDL2pp::Rect& area);
    // Marca la baldosa que está bajo el mouse: es a la que apunta un click.
    void draw_hovered_tile(const Zone& zona);
    // Posición en pantalla del slot `index` de la barra de inventario.
    SDL2pp::Rect slot_rect(size_t index) const;


    // Olvida la pose de los jugadores que ya no están en la partida o en mi
    // zona: si vuelven, aparecen de golpe en vez de deslizarse desde otra zona.
    void forget_missing_players(const GameState& partida);
    // Actualiza y devuelve la pose del jugador según su posición actual.
    const Pose& update_pose(PlayerId id, const Position& pos, Uint32 ahora);
    // Dónde se dibuja el jugador ahora: a mitad de camino si está dando un paso.
    WorldPixel pixel_of(const Pose& pose, Uint32 ahora) const;
    void draw_player(const GameState& partida, PlayerId id, const Pose& pose, Uint32 ahora);

public:
    static constexpr int ANCHO = 640;
    static constexpr int ALTO = 640;
    // Píxeles que ocupa una baldosa en pantalla (los tiles de los assets miden
    // 16 px: se dibujan al doble).
    static constexpr int TAM_JUGADOR = 32;

    static constexpr int TAM_SLOT = 40;
    static constexpr int SEPARACION_SLOTS = 4;
    static constexpr int MARGEN_BARRA = 8;

    explicit GameView(const std::string& title);
    // El slot de la barra de inventario en ese punto de la vista lógica (las
    // coordenadas de los eventos del mouse), o nullopt si no hay ninguno.
    std::optional<size_t> slot_at(int x, int y) const;
    // La baldosa de la zona que se ve en ese punto de la vista lógica.
    Position tile_at(int x, int y) const;
    // Dibuja la partida y, encima, el cartel de fin del día y el panel de
    // configuración si están abiertos.
    void render(const GameState& partida, const SettingsPanel& panel, const DayEndPanel& fin_dia);

    // Muestra un cuadro de mensaje modal sobre la ventana del juego.
    void show_message(const std::string& title, const std::string& text);

    GameView(const GameView&) = delete;
    GameView& operator=(const GameView&) = delete;
};

#endif
