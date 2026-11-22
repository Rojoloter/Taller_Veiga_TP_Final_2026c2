#include "audio_tracks.h"

#include <string>
#include <variant>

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
    return std::nullopt;
}

std::optional<SoundEffect> tool_sound(CharacterAnimation accion) {
    if (accion == CharacterAnimation::WATERING) {
        return SoundEffect::WATER;
    }
    return std::nullopt;
}
