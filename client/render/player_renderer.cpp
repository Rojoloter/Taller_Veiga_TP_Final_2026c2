#include "player_renderer.h"

#include <algorithm>
#include <cstdlib>

#include "../../common/game/walking.h"
#include "../../common/resources_path.h"

PlayerRenderer::PlayerRenderer(SDL2pp::Renderer& renderer, int tam_baldosa):
        renderer(renderer),
        pintor(renderer),
        globo_mareado(renderer, resource("Misc/expression_dazed.png")),
        tam_baldosa(tam_baldosa) {}

void PlayerRenderer::update(const GameState& partida, Uint32 ahora) {
    forget_missing_players(partida);
    for (const auto& [id, pos]: partida.get_players()) {
        if (partida.is_in_my_zone(id)) {
            update_pose(id, pos, step_duration_ms(partida.get_condition(id)), ahora);
        }
    }
}

void PlayerRenderer::forget_missing_players(const GameState& partida) {
    for (auto it = poses.begin(); it != poses.end();) {
        if (partida.get_players().count(it->first) == 0 || !partida.is_in_my_zone(it->first)) {
            acciones.erase(it->first);
            it = poses.erase(it);
        } else {
            ++it;
        }
    }
}

void PlayerRenderer::update_pose(PlayerId id, const Position& pos, Uint32 duracion_paso,
                                 Uint32 ahora) {
    const WorldPixel destino{pos.x * tam_baldosa, pos.y * tam_baldosa};
    const auto [it, nuevo] = poses.try_emplace(id, Pose{destino, pos, 0, false, duracion_paso});
    Pose& pose = it->second;
    if (nuevo || (pose.hasta.x == pos.x && pose.hasta.y == pos.y)) {
        return;
    }

    // Arranca desde donde se lo está dibujando: si el paso anterior no había
    // terminado, sigue de ahí y no salta.
    pose.desde = pixel_of(pose, ahora);
    const int distancia = std::abs(pos.x - pose.hasta.x) + std::abs(pos.y - pose.hasta.y);
    if (distancia > 1) {
        // No es un paso (por ejemplo, apareció en otro lado): no se desliza.
        pose.desde = destino;
    }
    if (pos.x != pose.hasta.x) {
        pose.espejado = pos.x < pose.hasta.x;
    }
    pose.hasta = pos;
    pose.inicio_paso = ahora;
    pose.duracion_paso = duracion_paso;
}

PlayerRenderer::WorldPixel PlayerRenderer::pixel_of(const Pose& pose, Uint32 ahora) const {
    const WorldPixel destino{pose.hasta.x * tam_baldosa, pose.hasta.y * tam_baldosa};
    const Uint32 transcurrido = ahora - pose.inicio_paso;
    if (transcurrido >= pose.duracion_paso) {
        return destino;
    }
    const float avance = static_cast<float>(transcurrido) / static_cast<float>(pose.duracion_paso);
    return WorldPixel{
            pose.desde.x + static_cast<int>(static_cast<float>(destino.x - pose.desde.x) * avance),
            pose.desde.y + static_cast<int>(static_cast<float>(destino.y - pose.desde.y) * avance)};
}

std::optional<PlayerRenderer::WorldPixel> PlayerRenderer::my_pixel(const GameState& partida,
                                                                   Uint32 ahora) const {
    const auto yo = poses.find(partida.get_my_id());
    if (yo == poses.end()) {
        return std::nullopt;
    }
    return pixel_of(yo->second, ahora);
}

void PlayerRenderer::draw(const GameState& partida, const Camera& camara, Uint32 ahora) {
    std::vector<std::pair<PlayerId, const Pose*>> jugadores;
    for (const auto& [id, pose]: poses) {
        jugadores.emplace_back(id, &pose);
    }
    // Los de más abajo se dibujan después, así quedan por delante.
    std::sort(jugadores.begin(), jugadores.end(), [&](const auto& a, const auto& b) {
        const int ya = pixel_of(*a.second, ahora).y;
        const int yb = pixel_of(*b.second, ahora).y;
        return ya < yb || (ya == yb && a.first < b.first);
    });
    for (const auto& [id, pose]: jugadores) {
        draw_player(partida, id, *pose, camara, ahora);
    }
}

void PlayerRenderer::start_action(PlayerId id, CharacterAnimation animacion,
                                  const Position& objetivo, Uint32 ahora) {
    acciones[id] = Action{animacion, ahora};
    const auto pose = poses.find(id);
    if (pose != poses.end() && objetivo.x != pose->second.hasta.x) {
        pose->second.espejado = objetivo.x < pose->second.hasta.x;
    }
}

void PlayerRenderer::draw_player(const GameState& partida, PlayerId id, const Pose& pose,
                                 const Camera& camara, Uint32 ahora) {
    const bool corriendo = ahora - pose.inicio_paso < pose.duracion_paso + MARGEN_CORRER_MS;
    CharacterAnimation animacion = corriendo ? CharacterAnimation::RUN : CharacterAnimation::IDLE;
    Uint32 duracion_frame = corriendo ? FRAME_CORRER_MS : FRAME_REPOSO_MS;
    Uint32 desde = 0;  // Las acciones arrancan en su primer frame.

    const auto accion = acciones.find(id);
    if (accion != acciones.end()) {
        const Uint32 transcurrido = ahora - accion->second.inicio;
        const CharacterAnimation de_la_accion = accion->second.animacion;
        if (transcurrido < static_cast<Uint32>(character_action_duration_ms(de_la_accion))) {
            animacion = de_la_accion;
            duracion_frame = static_cast<Uint32>(character_action_frame_ms(de_la_accion));
            desde = accion->second.inicio;
        } else {
            acciones.erase(accion);  // Terminó: vuelve a quieto o correr.
        }
    }

    // Los pies apoyan en el centro del borde inferior de la baldosa.
    const WorldPixel lugar = pixel_of(pose, ahora);
    const ScreenPoint esquina = camara.world_to_screen(lugar.x, lugar.y);
    if (partida.is_unconscious(id)) {
        draw_unconscious(partida, id, pose, esquina, ahora);
        return;
    }
    const SDL2pp::Point pies(esquina.x + tam_baldosa / 2, esquina.y + tam_baldosa);
    pintor.draw(partida.get_hairstyle(id), animacion,
                static_cast<int>((ahora - desde) / duracion_frame), pies, pose.espejado,
                ESCALA_PERSONAJE);
}

void PlayerRenderer::draw_unconscious(const GameState& partida, PlayerId id, const Pose& pose,
                                      const ScreenPoint& esquina, Uint32 ahora) {
    const SDL2pp::Point pies(esquina.x + tam_baldosa / 2 + CORRIMIENTO_ACOSTADO_X,
                             esquina.y + tam_baldosa + CORRIMIENTO_ACOSTADO_Y);
    pintor.draw_lying(partida.get_hairstyle(id), pies, pose.espejado, ESCALA_PERSONAJE);

    // El globo flota sobre la baldosa, subiendo y bajando.
    const int ancho = globo_mareado.GetWidth() * ESCALA_PERSONAJE;
    const int alto = globo_mareado.GetHeight() * ESCALA_PERSONAJE;
    const int rebote = (ahora / MEDIO_REBOTE_MS) % 2 == 0 ? 0 : -2;
    renderer.Copy(globo_mareado, SDL2pp::NullOpt,
                  SDL2pp::Rect(esquina.x + (tam_baldosa - ancho) / 2, esquina.y - alto / 2 + rebote,
                               ancho, alto));
}
