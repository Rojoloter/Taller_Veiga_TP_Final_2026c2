#ifndef AUDIO_TRACKS_H
#define AUDIO_TRACKS_H

#include <cstdint>
#include <optional>
#include <string>

#include "../../common/map/map.h"
#include "../../common/messages/events.h"
#include "../character/character_strips.h"
#include "../game/game_state.h"

// Qué suena y cuándo. No usa SDL: solo decide, así se puede testear. Lo
// reproduce AudioPlayer.

enum class MusicTrack { LOBBY, FARM, TOWN, CAVE, CAVE_DEEP };
enum class SoundEffect {
    TILL,
    WATER,
    PLANT,
    HARVEST,
    STEP_SOFT,   // Pasos sobre pasto, tierra o camino.
    STEP_STONE,  // Pasos sobre piedra (la mazmorra).
    DAY_END,
    MINE,        // El pico contra una roca.
    SWORD,       // Un golpe de espada.
    ENEMY_HIT,   // Un enemigo recibió daño o murió.
    CHEST_OPEN,  // Se abrió un cofre.
    COIN,        // Ganaste monedas de oro.
    MILK,        // Ordeñaste una vaca.
    EGG,         // Recogiste huevos.
    FAINT,       // Mi jugador cayó inconsciente.
    // Se cierra un trato con un comerciante (compra o venta). No sale de
    // sound_for: GameLoop lo decide mirando varios eventos del mismo lote
    // (ver process_server_events).
    TRADE,
};

// A partir de este nivel de la mazmorra (0 = el primero) suena la música de la
// parte profunda: es donde empieza a aparecer el oro (sala 6 en adelante).
constexpr uint8_t PRIMER_NIVEL_PROFUNDO = 5;

// La música de la zona donde está el jugador.
MusicTrack music_for_zone(ZoneId zona);

// Archivos, relativos a la carpeta de assets.
std::string music_file(MusicTrack pista);
// Algunos efectos tienen varias versiones que se van alternando (los pasos
// tienen pie izquierdo y derecho, así no suenan siempre igual). `variante` va
// de 0 a effect_variants(efecto) - 1.
int effect_variants(SoundEffect efecto);
std::string effect_file(SoundEffect efecto, int variante = 0);

// Volumen propio de cada efecto, en porcentaje (100 = como está el archivo). Se
// multiplica con el volumen de sonido del panel de configuración. Los pasos van
// más bajos porque suenan en cada baldosa.
constexpr int VOLUMEN_PASOS = 45;
int effect_volume(SoundEffect efecto);

// El efecto que acompaña a un evento del server, o nullopt si no suena nada.
// `antes` es el estado de la partida antes de aplicar el evento: el sonido sale
// de lo que cambió (una baldosa que pasó a estar arada, plantada o cosechada,
// mi jugador que dio un paso, el día que terminó).
//
// Mientras se entra a la partida el server manda el estado de la granja (las
// baldosas ya aradas): eso no suena. Se sabe que se terminó de entrar porque
// el último mensaje de la entrada es el estado del jugador (PLAYER_STATUS).
std::optional<SoundEffect> sound_for(const GameState& antes, const ServerMessage& evento);

// El efecto que acompaña a la animación de una herramienta, o nullopt si esa
// herramienta no tiene sonido propio. Suena siempre que se usa, aunque no
// cambie nada en el mundo (como en el juego original: la regadera suena
// aunque el cultivo no necesite agua).
std::optional<SoundEffect> tool_sound(CharacterAnimation accion);

#endif
