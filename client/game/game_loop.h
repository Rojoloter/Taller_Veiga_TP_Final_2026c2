#ifndef GAME_LOOP_H
#define GAME_LOOP_H

#include <chrono>

#include "../../common/messages/player_events.h"
#include "../audio/audio_player.h"
#include "../hud/chat/chat_box.h"
#include "../hud/chest/chest_panel.h"
#include "../hud/controls/controls_panel.h"
#include "../hud/day_end/day_end_panel.h"
#include "../hud/game_completed/game_completed_panel.h"
#include "../hud/gift/gift_panel.h"
#include "../hud/map/world_map.h"
#include "../lobby/lobby.h"
#include "../network/client_protocol.h"
#include "../network/connection.h"
#include "../render/game_view.h"
#include "../settings/settings_panel.h"

#include "collect_popups.h"
#include "game_state.h"
#include "input_handler.h"
#include "movement_repeater.h"

// Fase de partida del cliente. En cada frame:
//   1. traduce el parser del jugador a comandos para el server,
//   2. aplica al GameState los eventos que llegaron del server,
//   3. dibuja el GameState,
//   4. espera hasta el próximo frame.
// El cliente no toma decisiones de juego: solo dibuja lo que dice el server.
//
// ESC abre y cierra el panel de configuración. Mientras está abierto el
// teclado y el mouse van al panel y el personaje no se mueve, pero la partida
// sigue de fondo (es multijugador: el server no se pausa).
//
// Cuando termina el día aparece un cartel con el botón Ok (también sirve
// ENTER): hasta que todos lo dan nadie se mueve, y al darlo el server guarda.
//
// Click izquierdo: usa el objeto elegido sobre la baldosa (arar, regar,
// plantar...). Click derecho: interactúa con la baldosa (cosechar...).
//
// M abre y cierra el mapa general (ESC también lo cierra). H abre y cierra la
// pantalla de controles (también se abre desde el panel de configuración).
//
// ENTER abre el chat; con el chat abierto el teclado escribe, ENTER manda el
// mensaje y ESC lo cierra sin mandar.
class GameLoop {
    static constexpr std::chrono::milliseconds FRAME_DURATION{16};  // ~60 FPS

    Connection conexion;
    GameState partida;
    GameView imagen;
    InputHandler parser;
    MovementRepeater caminata;
    AudioPlayer& audio;
    SettingsPanel panel;
    DayEndPanel fin_dia;
    GiftPanel regalo;
    ChestPanel cofre;
    GameCompletedPanel felicitacion;
    // Los íconos de leche y huevos que suben de los animales al recolectarlos.
    CollectPopups recolecciones;
    ChatBox chat;
    WorldMap mapa_general;
    ControlsPanel controles;
    // Hasta cuándo dura la acción que está haciendo mi personaje (en ms de
    // SDL_GetTicks): mientras tanto no camina ni empieza otra.
    Uint32 accion_hasta = 0;
    bool running = true;

    void handle_input();
    // Manda el próximo paso si hay una dirección apretada y ya toca.
    void send_movement();
    // Click izquierdo (en la vista lógica): elige un slot de la barra, o usa el
    // objeto elegido sobre la baldosa del mapa.
    void handle_click(int x, int y);
    // Click derecho (en la vista lógica): interactúa con la baldosa del mapa,
    // sin usar el objeto elegido.
    void handle_right_click(int x, int y);
    // Con el día terminado solo se puede dar el Ok (botón o ENTER).
    void handle_day_end_event(const SDL_Event& event);
    // Con un regalo esperando respuesta: un click en Aceptar o Rechazar.
    void handle_gift_click(int x, int y);
    // Con un cofre abierto: un casillero del cofre lo trae al inventario, uno
    // de la barra lo guarda en el cofre, y la cruz lo cierra.
    void handle_chest_click(int x, int y);
    // Con el cartel de fin del juego: el botón, Enter o ESC lo cierran.
    void handle_game_completed_event(const SDL_Event& event);
    // Cierra el cofre abierto (y le avisa al server).
    void close_chest();
    // Da el Ok al fin del día (una sola vez).
    void confirm_day_end();
    // Con el chat abierto, el teclado escribe: nada mueve al personaje.
    void handle_chat_event(const SDL_Event& event);
    void open_chat();
    void close_chat();
    // Pasa al panel de configuración un evento del mouse y hace lo que pida.
    void handle_panel_event(const SDL_Event& event);
    // Con la pantalla de controles abierta: solo se puede cerrar.
    void handle_controls_event(const SDL_Event& event);
    void open_controls();
    void do_panel_action(PanelAction accion);
    // Aplica al GameState los eventos del server y hace sonar lo que corresponda.
    void process_server_events();
    // Otro jugador usó una herramienta: se lo ve haciendo la acción.
    void animate_other_player(const PlayerActionEvent& accion);
    // La música de la zona donde estoy.
    void update_music();

public:
    // `protocol` ya tiene que estar unido a una partida (pasó por el Lobby).
    // `audio` es el del cliente (ya suena la música del lobby).
    GameLoop(ClientProtocol& protocol, const LobbyResult& resultado, AudioPlayer& audio);

    // Corre hasta que el jugador cierra el juego o el server cierra la
    // conexión (en ese caso se lo avisa al jugador antes de volver).
    void run();

    GameLoop(const GameLoop&) = delete;
    GameLoop& operator=(const GameLoop&) = delete;
};

#endif
