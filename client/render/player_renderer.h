#ifndef PLAYER_RENDERER_H
#define PLAYER_RENDERER_H

#include <map>
#include <optional>
#include <utility>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../character/character_paint.h"
#include "../game/game_state.h"

#include "camera.h"

// Dibuja a los jugadores de mi zona. El server solo manda la baldosa en la que
// está cada uno: cuando cambia, el personaje se desliza desde donde se lo
// estaba dibujando hasta la baldosa nueva (en MovementRepeater::DURACION_PASO_MS),
// con la animación de correr.
//
// En cada frame: update() con las posiciones del GameState, después la cámara
// sigue a my_pixel(), y por último draw().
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
    };

    CharacterPainter pintor;
    int tam_baldosa;
    std::map<PlayerId, Pose> poses;

    // Olvida la pose de los jugadores que ya no están en la partida o en mi
    // zona: si vuelven, aparecen de golpe en vez de deslizarse desde otra zona.
    void forget_missing_players(const GameState& partida);
    // Actualiza la pose del jugador según su posición actual.
    void update_pose(PlayerId id, const Position& pos, Uint32 ahora);
    // Dónde se dibuja el jugador ahora: a mitad de camino si está dando un paso.
    WorldPixel pixel_of(const Pose& pose, Uint32 ahora) const;
    void draw_player(const GameState& partida, PlayerId id, const Pose& pose, const Camera& camara,
                     Uint32 ahora);

public:
    PlayerRenderer(SDL2pp::Renderer& renderer, int tam_baldosa);

    // Actualiza las poses con las posiciones que mandó el server.
    void update(const GameState& partida, Uint32 ahora);

    // Dónde se dibuja mi jugador (para que la cámara lo siga), o nullopt si
    // todavía no llegó mi posición.
    std::optional<WorldPixel> my_pixel(const GameState& partida, Uint32 ahora) const;

    // Dibuja a los jugadores de mi zona: los de más abajo, por delante.
    void draw(const GameState& partida, const Camera& camara, Uint32 ahora);

    PlayerRenderer(const PlayerRenderer&) = delete;
    PlayerRenderer& operator=(const PlayerRenderer&) = delete;
};

#endif
