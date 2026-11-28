#ifndef GAME_VIEW_H
#define GAME_VIEW_H

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../../common/messages/types.h"
#include "../game/collect_popups.h"
#include "../game/game_state.h"
#include "../hud/chat/chat_box.h"
#include "../hud/chat/chat_view.h"
#include "../hud/chest/chest_panel.h"
#include "../hud/chest/chest_panel_view.h"
#include "../hud/clock_view.h"
#include "../hud/controls/controls_panel.h"
#include "../hud/controls/controls_panel_view.h"
#include "../hud/day_end/day_end_panel.h"
#include "../hud/day_end/day_end_panel_view.h"
#include "../hud/game_completed/game_completed_panel.h"
#include "../hud/game_completed/game_completed_panel_view.h"
#include "../hud/gift/gift_panel.h"
#include "../hud/gift/gift_panel_view.h"
#include "../hud/hotbar_view.h"
#include "../hud/map/world_map.h"
#include "../hud/map/world_map_view.h"
#include "../hud/status_view.h"
#include "../hud/unconscious_view.h"
#include "../settings/settings_panel.h"
#include "../settings/settings_panel_view.h"

#include "camera.h"
#include "map_renderer.h"
#include "player_renderer.h"
#include "sdl_subsystem.h"

// Ventana SDL de la partida: dibuja el GameState. Coordina las partes que
// dibujan cada cosa (el mapa, los jugadores, el HUD y los paneles) y el orden
// en que se dibujan: lo de más abajo en render() queda por encima.
class GameView {
    // Solo el video: al cerrar la ventana no se apaga el audio (ver SdlSubsystem).
    SdlSubsystem video;
    SDL2pp::SDLTTF ttf;  // Para los textos; tiene que vivir más que las fuentes.
    SDL2pp::Window window;
    SDL2pp::Renderer renderer;
    Camera camara;
    MapRenderer mapa;
    PlayerRenderer jugadores;
    ClockView reloj;
    StatusView estado;
    UnconsciousView vista_desmayo;
    HotbarView barra;
    ChatView vista_chat;
    WorldMapView vista_mapa;
    DayEndPanelView vista_fin_dia;
    GiftPanelView vista_regalo;
    ChestPanelView vista_cofre;
    GameCompletedPanelView vista_felicitacion;
    SettingsPanelView vista_panel;
    ControlsPanelView vista_controles;

    // Dónde está el mouse, en la vista lógica (las coordenadas de los eventos).
    SDL_Point mouse_position() const;

    // Marca la baldosa que está bajo el mouse: es a la que apuntan los clicks.
    // Si hay un mueble seleccionado, marca todas las baldosas que ocuparía.
    void draw_hovered_tile(const GameState& partida);

public:
    static constexpr int ANCHO = 640;
    static constexpr int ALTO = 640;
    // Píxeles que ocupa una baldosa en pantalla (los tiles de los assets miden
    // 16 px: se dibujan al doble).
    static constexpr int TAM_BALDOSA = 32;

    explicit GameView(const std::string& title);

    // El slot de la barra de inventario en ese punto de la vista lógica (las
    // coordenadas de los eventos del mouse), o nullopt si no hay ninguno.
    std::optional<size_t> slot_at(int x, int y) const;
    // La baldosa de la zona que se ve en ese punto de la vista lógica.
    Position tile_at(int x, int y) const;
    // El jugador hace una acción con una herramienta, mirando hacia `objetivo`.
    void play_action(PlayerId id, CharacterAnimation animacion, const Position& objetivo);

    // Dibuja la partida y, encima, el chat, el mapa general, el cartel del
    // regalo, el de fin del día y el panel de configuración si están abiertos.
    // `recolecciones`: los íconos de leche y huevos recién recolectados.
    // `cofre`: el panel del cofre abierto (se dibuja si hay uno abierto).
    // `felicitacion`: el cartel de que se terminó el juego (si se completó).
    void render(const GameState& partida, const SettingsPanel& panel, const DayEndPanel& fin_dia,
                const GiftPanel& regalo, const ChestPanel& cofre,
                const GameCompletedPanel& felicitacion, const ChatBox& chat,
                const WorldMap& mapa_general, const ControlsPanel& controles,
                const std::vector<CollectPopup>& recolecciones);

    // Muestra un cuadro de mensaje modal sobre la ventana del juego.
    void show_message(const std::string& title, const std::string& text);

    GameView(const GameView&) = delete;
    GameView& operator=(const GameView&) = delete;
};

#endif
