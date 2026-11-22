#include "audio_tracks.h"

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

std::string effect_file(SoundEffect efecto) {
    switch (efecto) {
        case SoundEffect::TILL:
            return "Audio/sfx/till.ogg";
        case SoundEffect::WATER:
            return "Audio/sfx/water.ogg";
    }
    return "";
}

std::optional<SoundEffect> sound_for(const GameState& antes, const ServerMessage& evento) {
    const auto* tierra = std::get_if<SoilUpdatedEvent>(&evento);
    const bool termino_de_entrar = antes.get_status().max_health != 0;
    // La tierra es de la granja: desde otra zona no se escucha.
    if (!tierra || !termino_de_entrar || antes.get_zone().get_kind() != ZoneKind::FARM) {
        return std::nullopt;
    }

    const auto previa = antes.get_soil().find({tierra->pos.x, tierra->pos.y});
    const bool estaba_arada = previa != antes.get_soil().end() && previa->second.treated;
    if (!estaba_arada && tierra->treated) {
        return SoundEffect::TILL;
    }
    // Regar no sale de acá: suena cada vez que se usa la regadera, junto con la
    // animación (ver tool_sound), aunque el cultivo no pidiera agua.
    return std::nullopt;
}

std::optional<SoundEffect> tool_sound(CharacterAnimation accion) {
    if (accion == CharacterAnimation::WATERING) {
        return SoundEffect::WATER;
    }
    return std::nullopt;
}
