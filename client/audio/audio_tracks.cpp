#include "audio_tracks.h"

#include <algorithm>
#include <string>
#include <variant>
#include <vector>

MusicTrack music_for_zone(ZoneId zona) {
    switch (zona.kind) {
        case ZoneKind::FARM:
        case ZoneKind::CABIN:
            return MusicTrack::FARM;
        case ZoneKind::TOWN:
            return MusicTrack::TOWN;
        case ZoneKind::CAVE:
            return zona.level >= PRIMER_NIVEL_PROFUNDO ? MusicTrack::CAVE_DEEP : MusicTrack::CAVE;
    }
    return MusicTrack::FARM;
}

std::string music_file(MusicTrack pista) {
    switch (pista) {
        case MusicTrack::LOBBY:
            return "Audio/music/lobby.ogg";
        case MusicTrack::FARM:
            return "Audio/music/farm.ogg";
        case MusicTrack::TOWN:
            return "Audio/music/town.ogg";
        case MusicTrack::CAVE:
            return "Audio/music/cave.ogg";
        case MusicTrack::CAVE_DEEP:
            return "Audio/music/cave_deep.ogg";
    }
    return "";
}

namespace {

// Pasos: 6 por superficie, alternando pie izquierdo y derecho.
constexpr int VARIANTES_PASOS = 6;

// Lo que suena en la tierra de la granja según cómo cambió una baldosa.
std::optional<SoundEffect> soil_sound(const GameState& antes, const SoilUpdatedEvent& tierra) {
    // La tierra es de la granja: desde otra zona no se escucha.
    if (antes.get_zone().get_kind() != ZoneKind::FARM) {
        return std::nullopt;
    }
    const auto previa = antes.get_soil().find({tierra.pos.x, tierra.pos.y});
    const bool la_conocia = previa != antes.get_soil().end();
    const bool estaba_arada = la_conocia && previa->second.treated;
    const bool tenia_cultivo = la_conocia && previa->second.has_crop;
    const bool estaba_lista = la_conocia && previa->second.has_crop && previa->second.ready;

    if (!estaba_arada && tierra.treated) {
        return SoundEffect::TILL;
    }
    if (!tenia_cultivo && tierra.has_crop) {
        return SoundEffect::PLANT;
    }
    // Cosechar saca el cultivo, o lo deja creciendo de nuevo (la frutilla).
    if (estaba_lista && !(tierra.has_crop && tierra.ready)) {
        return SoundEffect::HARVEST;
    }
    // Regar no sale de acá: suena cada vez que se usa la regadera, junto con la
    // animación (ver tool_sound), aunque el cultivo no pidiera agua.
    return std::nullopt;
}

// Un enemigo del nivel donde estoy recibió daño o murió.
std::optional<SoundEffect> enemy_sound(const GameState& antes, const EnemiesEvent& evento) {
    const std::optional<ZoneId> mi_zona = antes.get_my_zone();
    if (!mi_zona || mi_zona->kind != ZoneKind::CAVE || mi_zona->level != evento.level) {
        return std::nullopt;
    }
    const std::vector<EnemyInfo>& antes_enemigos = antes.get_enemies_here();
    for (const EnemyInfo& enemigo: evento.enemies) {
        const auto previo =
                std::find_if(antes_enemigos.begin(), antes_enemigos.end(),
                             [&enemigo](const EnemyInfo& e) { return e.id == enemigo.id; });
        if (previo == antes_enemigos.end()) {
            continue;  // Recién aparece: no es que lo lastimaron.
        }
        if (enemigo.health < previo->health || (previo->alive && !enemigo.alive)) {
            return SoundEffect::ENEMY_HIT;
        }
    }
    return std::nullopt;
}

// Un cofre abandonado de mi nivel de la mina que estaba cerrado ahora está
// abierto: alguien lo abrió. Al entrar al nivel llegan todos de golpe (los
// abiertos de antes también): esos no suenan, porque antes no los conocía.
std::optional<SoundEffect> mine_chest_sound(const GameState& antes, const MineChestsEvent& evento) {
    const std::optional<ZoneId> mi_zona = antes.get_my_zone();
    if (!mi_zona || mi_zona->kind != ZoneKind::CAVE || mi_zona->level != evento.level) {
        return std::nullopt;
    }
    const std::vector<MineChestInfo> antes_cofres = antes.get_mine_chests_here();
    const bool se_abrio_uno = std::any_of(
            evento.chests.begin(), evento.chests.end(), [&](const MineChestInfo& cofre) {
                return cofre.opened && std::any_of(antes_cofres.begin(), antes_cofres.end(),
                                                   [&cofre](const MineChestInfo& previo) {
                                                       return previo.pos.x == cofre.pos.x &&
                                                              previo.pos.y == cofre.pos.y &&
                                                              !previo.opened;
                                                   });
            });
    return se_abrio_uno ? std::optional(SoundEffect::CHEST_OPEN) : std::nullopt;
}

// Un animal de la granja que tenía producto dejó de tenerlo: alguien lo recolectó.
std::optional<SoundEffect> animal_product_sound(const GameState& antes,
                                                const AnimalsEvent& evento) {
    if (antes.get_zone().get_kind() != ZoneKind::FARM) {
        return std::nullopt;
    }
    const std::vector<AnimalInfo>& anteriores = antes.get_animals();
    for (const AnimalInfo& animal: evento.animals) {
        const auto previo =
                std::find_if(anteriores.begin(), anteriores.end(),
                             [&animal](const AnimalInfo& a) { return a.id == animal.id; });
        if (previo != anteriores.end() && previo->has_product && !animal.has_product) {
            return animal.kind == AnimalKind::COW ? SoundEffect::MILK : SoundEffect::EGG;
        }
    }
    return std::nullopt;
}

// Mis pasos (los de los demás no: con varios jugadores sería un ruido constante).
std::optional<SoundEffect> step_sound(const GameState& antes, const PlayerMovedEvent& paso) {
    if (paso.id != antes.get_my_id()) {
        return std::nullopt;
    }
    // Al cambiar de zona no es un paso (y la zona nueva todavía no llegó).
    const std::optional<ZoneId> mi_zona = antes.get_my_zone();
    if (!mi_zona || !(*mi_zona == paso.zone)) {
        return std::nullopt;
    }
    const auto donde_estaba = antes.get_players().find(paso.id);
    if (donde_estaba == antes.get_players().end() ||
        (donde_estaba->second.x == paso.pos.x && donde_estaba->second.y == paso.pos.y)) {
        return std::nullopt;  // No se movió.
    }
    const Zone& zona = antes.get_zone();
    if (paso.pos.x < 0 || paso.pos.y < 0 || paso.pos.x >= zona.get_width() ||
        paso.pos.y >= zona.get_height()) {
        return std::nullopt;
    }
    const GroundType suelo = zona.get_ground(paso.pos.x, paso.pos.y);
    const bool piedra = zona.get_kind() == ZoneKind::CAVE || suelo == GroundType::STONE ||
                        suelo == GroundType::WALL;
    return piedra ? SoundEffect::STEP_STONE : SoundEffect::STEP_SOFT;
}

}  // namespace

int effect_variants(SoundEffect efecto) {
    return efecto == SoundEffect::STEP_SOFT || efecto == SoundEffect::STEP_STONE ? VARIANTES_PASOS :
                                                                                   1;
}

int effect_volume(SoundEffect efecto) {
    return efecto == SoundEffect::STEP_SOFT || efecto == SoundEffect::STEP_STONE ? VOLUMEN_PASOS :
                                                                                   100;
}

std::string effect_file(SoundEffect efecto, int variante) {
    const std::string numero = std::to_string(variante + 1);
    switch (efecto) {
        case SoundEffect::TILL:
            return "Audio/sfx/till.ogg";
        case SoundEffect::WATER:
            return "Audio/sfx/water.ogg";
        case SoundEffect::PLANT:
            return "Audio/sfx/plant.ogg";
        case SoundEffect::HARVEST:
            return "Audio/sfx/harvest.ogg";
        case SoundEffect::STEP_SOFT:
            return "Audio/sfx/step_sand_" + numero + ".ogg";
        case SoundEffect::STEP_STONE:
            return "Audio/sfx/step_stone_" + numero + ".ogg";
        case SoundEffect::DAY_END:
            return "Audio/sfx/day_end.ogg";
        case SoundEffect::MINE:
            return "Audio/sfx/mine.ogg";
        case SoundEffect::SWORD:
            return "Audio/sfx/sword.ogg";
        case SoundEffect::ENEMY_HIT:
            return "Audio/sfx/enemy_hit.ogg";
        case SoundEffect::CHEST_OPEN:
            return "Audio/sfx/chest_open.ogg";
        case SoundEffect::COIN:
            return "Audio/sfx/coin.ogg";
        case SoundEffect::MILK:
            return "Audio/sfx/milk.ogg";
        case SoundEffect::EGG:
            return "Audio/sfx/egg.ogg";
        case SoundEffect::FAINT:
            return "Audio/sfx/faint.ogg";
        case SoundEffect::TRADE:
            return "Audio/sfx/trade.ogg";
    }
    return "";
}

std::optional<SoundEffect> sound_for(const GameState& antes, const ServerMessage& evento) {
    // Mientras se entra a la partida llega el estado del mundo: eso no suena.
    const bool termino_de_entrar = antes.get_status().max_health != 0;
    if (!termino_de_entrar) {
        return std::nullopt;
    }
    if (const auto* tierra = std::get_if<SoilUpdatedEvent>(&evento)) {
        return soil_sound(antes, *tierra);
    }
    if (const auto* paso = std::get_if<PlayerMovedEvent>(&evento)) {
        return step_sound(antes, *paso);
    }
    if (std::holds_alternative<DayEndedEvent>(evento)) {
        return SoundEffect::DAY_END;
    }
    if (const auto* enemigos = std::get_if<EnemiesEvent>(&evento)) {
        return enemy_sound(antes, *enemigos);
    }
    if (std::holds_alternative<ChestContentsEvent>(evento)) {
        // Llega al abrirlo y cada vez que cambia: solo suena la primera vez.
        return antes.get_open_chest() ? std::nullopt : std::optional(SoundEffect::CHEST_OPEN);
    }
    if (const auto* cofres = std::get_if<MineChestsEvent>(&evento)) {
        return mine_chest_sound(antes, *cofres);
    }
    if (const auto* estado = std::get_if<PlayerStatusEvent>(&evento)) {
        return estado->gold > antes.get_status().gold ? std::optional(SoundEffect::COIN) :
                                                        std::nullopt;
    }
    if (const auto* animales = std::get_if<AnimalsEvent>(&evento)) {
        return animal_product_sound(antes, *animales);
    }
    if (const auto* condicion = std::get_if<PlayerConditionEvent>(&evento)) {
        return condicion->id == antes.get_my_id() &&
                               condicion->condition == PlayerCondition::UNCONSCIOUS ?
                       std::optional(SoundEffect::FAINT) :
                       std::nullopt;
    }
    return std::nullopt;
}

std::optional<SoundEffect> tool_sound(CharacterAnimation accion) {
    switch (accion) {
        case CharacterAnimation::WATERING:
            return SoundEffect::WATER;
        case CharacterAnimation::MINING:
            return SoundEffect::MINE;
        case CharacterAnimation::ATTACK:
            return SoundEffect::SWORD;
        default:
            return std::nullopt;
    }
}
