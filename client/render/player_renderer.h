#ifndef PLAYER_RENDERER_H
#define PLAYER_RENDERER_H

#include <map>
#include <optional>
#include <utility>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../../common/messages/types.h"
#include "../character/character_paint.h"
#include "../game/game_state.h"

#include "camera.h"

// Dibuja a los jugadores de mi zona. El server solo manda la baldosa en la que
// está cada uno: cuando cambia, el personaje se desliza desde donde se lo
// estaba dibujando hasta la baldosa nueva (en lo que dura un paso de ese
// jugador: el doble si está agotado, ver common/game/walking.h), con la animación de correr.
//
// En cada frame: update() con las posiciones del GameState, después la cámara
// sigue a my_pixel(), y por último draw().
//
// Cualquier jugador desmayado (PLAYER_CONDITION) se dibuja acostado. Las
// acciones (cavar, regar...) se animan con start_action(): las mías al hacer
// click, las de los demás cuando llega su PLAYER_ACTION.
class PlayerRenderer {
public:
    // Punto en píxeles del mundo (no de la pantalla).
    struct WorldPixel {
        int x;
        int y;
    };

private:
    // Después de terminar un paso, el personaje sigue con la animación de
    // correr un ratito más: si el próximo paso llega un poco tarde (la red), no
    // parpadea entre correr y quieto mientras se mantiene la tecla.
    static constexpr Uint32 MARGEN_CORRER_MS = 100;
    static constexpr Uint32 FRAME_REPOSO_MS = 120;
    static constexpr Uint32 FRAME_CORRER_MS = 80;
    // Los sprites se agrandan para que el personaje ocupe una baldosa.
    static constexpr int ESCALA_PERSONAJE = 2;

    // Lo que hace falta recordar de cada jugador para animarlo.
    struct Pose {
        WorldPixel desde;
        Position hasta;
        Uint32 inicio_paso;
        bool espejado;
        // Lo que tarda el paso que está dando (agotado, el doble).
        Uint32 duracion_paso;
    };

    // El cuerpo acostado (ver CharacterPainter::draw_lying) queda a la derecha
    // de los pies: se lo corre para que quede centrado en su baldosa.
    static constexpr int CORRIMIENTO_ACOSTADO_X = -19;
    static constexpr int CORRIMIENTO_ACOSTADO_Y = -14;
    // El globo de mareado sube y baja cada este tiempo.
    static constexpr Uint32 MEDIO_REBOTE_MS = 400;

    SDL2pp::Renderer& renderer;
    // Una acción con una herramienta (cavar, regar...) que se está viendo.
    struct Action {
        CharacterAnimation animacion;
        Uint32 inicio;
    };

    CharacterPainter pintor;
    SDL2pp::Texture globo_mareado;
    int tam_baldosa;
    std::map<PlayerId, Pose> poses;
    std::map<PlayerId, Action> acciones;

    // Olvida la pose de los jugadores que ya no están en la partida o en mi
    // zona: si vuelven, aparecen de golpe en vez de deslizarse desde otra zona.
    void forget_missing_players(const GameState& partida);
    // Actualiza la pose del jugador según su posición actual.
    void update_pose(PlayerId id, const Position& pos, Uint32 duracion_paso, Uint32 ahora);
    // Dónde se dibuja el jugador ahora: a mitad de camino si está dando un paso.
    WorldPixel pixel_of(const Pose& pose, Uint32 ahora) const;
    void draw_player(const GameState& partida, PlayerId id, const Pose& pose, const Camera& camara,
                     Uint32 ahora);
    // Acostado en el piso, con un globo de mareado arriba. `esquina` es la de
    // su baldosa en la pantalla.
    void draw_unconscious(const GameState& partida, PlayerId id, const Pose& pose,
                          const ScreenPoint& esquina, Uint32 ahora);

public:
    PlayerRenderer(SDL2pp::Renderer& renderer, int tam_baldosa);

    // Actualiza las poses con las posiciones que mandó el server.
    void update(const GameState& partida, Uint32 ahora);

    // Dónde se dibuja mi jugador (para que la cámara lo siga), o nullopt si
    // todavía no llegó mi posición.
    std::optional<WorldPixel> my_pixel(const GameState& partida, Uint32 ahora) const;

    // Dibuja a los jugadores de mi zona: los de más abajo, por delante.
    void draw(const GameState& partida, const Camera& camara, Uint32 ahora);

    // El jugador hace una acción con una herramienta (se ve una vez, en vez de
    // estar quieto o correr). Mira hacia la baldosa `objetivo`.
    void start_action(PlayerId id, CharacterAnimation animacion, const Position& objetivo,
                      Uint32 ahora);

    PlayerRenderer(const PlayerRenderer&) = delete;
    PlayerRenderer& operator=(const PlayerRenderer&) = delete;
};

#endif
