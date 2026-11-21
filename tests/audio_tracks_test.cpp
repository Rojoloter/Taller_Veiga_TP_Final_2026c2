#include "client/audio/audio_tracks.h"

#include <gtest/gtest.h>

#include "common/resources_path.h"

namespace {

constexpr PlayerId YO = 1;

// Una partida en la granja, con la entrada terminada (ya llegó mi estado).
GameState partida_en_la_granja() {
    GameState partida(YO);
    partida.update(ZoneEvent{Zone(ZoneKind::FARM, 10, 10)});
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, ZoneId{ZoneKind::FARM}, 0});
    partida.update(PlayerStatusEvent{100, 100, 100, 100});
    return partida;
}

SoilUpdatedEvent baldosa(bool arada, bool cultivo, bool agua) {
    return SoilUpdatedEvent{{3, 4}, arada, cultivo, agua, false, CropType::GREEN_ONION};
}

}  // namespace

// --- Música ---

TEST(AudioTracks, EachZoneHasItsMusic) {
    EXPECT_EQ(music_for_zone({ZoneKind::FARM}), MusicTrack::FARM);
    EXPECT_EQ(music_for_zone({ZoneKind::TOWN}), MusicTrack::TOWN);
}

// La mazmorra cambia de música donde empieza a aparecer el oro.
TEST(AudioTracks, DeepCaveLevelsHaveTheirOwnMusic) {
    EXPECT_EQ(music_for_zone({ZoneKind::CAVE, 0}), MusicTrack::CAVE);
    EXPECT_EQ(music_for_zone({ZoneKind::CAVE, PRIMER_NIVEL_PROFUNDO - 1}), MusicTrack::CAVE);
    EXPECT_EQ(music_for_zone({ZoneKind::CAVE, PRIMER_NIVEL_PROFUNDO}), MusicTrack::CAVE_DEEP);
    EXPECT_EQ(music_for_zone({ZoneKind::CAVE, 9}), MusicTrack::CAVE_DEEP);
}

TEST(AudioTracks, EveryFileIsInTheAssets) {
    for (const MusicTrack pista: {MusicTrack::LOBBY, MusicTrack::FARM, MusicTrack::TOWN,
                                  MusicTrack::CAVE, MusicTrack::CAVE_DEEP}) {
        EXPECT_NO_THROW(resource(music_file(pista))) << music_file(pista);
    }
    for (const SoundEffect efecto: {SoundEffect::TILL, SoundEffect::WATER}) {
        EXPECT_NO_THROW(resource(effect_file(efecto))) << effect_file(efecto);
    }
}

// --- Efectos ---

TEST(AudioTracks, TillingSounds) {
    const GameState partida = partida_en_la_granja();
    EXPECT_EQ(sound_for(partida, baldosa(true, false, false)), SoundEffect::TILL);
}

// Regar suena con la animación de la regadera, no con el evento del server
// (si no, sonaría dos veces cuando el cultivo pedía agua).
TEST(AudioTracks, WateringSoundsWithTheWateringCan) {
    GameState partida = partida_en_la_granja();
    partida.update(baldosa(true, true, true));  // Plantado y pidiendo agua.
    EXPECT_EQ(sound_for(partida, baldosa(true, true, false)), std::nullopt);
    EXPECT_EQ(tool_sound(CharacterAnimation::WATERING), SoundEffect::WATER);
}

// Las herramientas sin sonido propio todavía no suenan al usarlas (la pala
// suena cuando la tierra queda arada).
TEST(AudioTracks, OtherToolsHaveNoOwnSoundYet) {
    EXPECT_EQ(tool_sound(CharacterAnimation::DIG), std::nullopt);
    EXPECT_EQ(tool_sound(CharacterAnimation::MINING), std::nullopt);
    EXPECT_EQ(tool_sound(CharacterAnimation::ATTACK), std::nullopt);
}

// Una cosecha también deja de "pedir agua", pero no es regar.
TEST(AudioTracks, HarvestingIsNotWatering) {
    GameState partida = partida_en_la_granja();
    partida.update(baldosa(true, true, true));
    EXPECT_EQ(sound_for(partida, baldosa(true, false, false)), std::nullopt);
}

// Al entrar llega la tierra que ya araron los demás: eso no suena.
TEST(AudioTracks, NoSoundsWhileJoining) {
    GameState partida(YO);
    partida.update(ZoneEvent{Zone(ZoneKind::FARM, 10, 10)});
    EXPECT_EQ(sound_for(partida, baldosa(true, false, false)), std::nullopt);
}

// Desde otra zona no se escucha lo que pasa en la granja.
TEST(AudioTracks, NoFarmSoundsFromAnotherZone) {
    GameState partida = partida_en_la_granja();
    partida.update(ZoneEvent{Zone(ZoneKind::TOWN, 10, 10)});
    EXPECT_EQ(sound_for(partida, baldosa(true, false, false)), std::nullopt);
}

// Otros eventos no suenan.
TEST(AudioTracks, OtherEventsAreSilent) {
    const GameState partida = partida_en_la_granja();
    EXPECT_EQ(sound_for(partida, TimeUpdatedEvent{1, 30}), std::nullopt);
}
