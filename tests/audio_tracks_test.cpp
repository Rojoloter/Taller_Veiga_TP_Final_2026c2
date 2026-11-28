#include "client/audio/audio_tracks.h"

#include <gtest/gtest.h>

#include "common/game/crop_type.h"
#include "common/map/map.h"
#include "common/messages/mine_events.h"
#include "common/messages/player_events.h"
#include "common/messages/types.h"
#include "common/messages/world_events.h"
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

const SoundEffect TODOS_LOS_EFECTOS[] = {
        SoundEffect::TILL,      SoundEffect::WATER,      SoundEffect::PLANT,
        SoundEffect::HARVEST,   SoundEffect::STEP_SOFT,  SoundEffect::STEP_STONE,
        SoundEffect::DAY_END,   SoundEffect::MINE,       SoundEffect::SWORD,
        SoundEffect::ENEMY_HIT, SoundEffect::CHEST_OPEN, SoundEffect::COIN,
        SoundEffect::MILK,      SoundEffect::EGG,        SoundEffect::FAINT,
        SoundEffect::TRADE};

// Un enemigo en la mazmorra, en el nivel 0, con una vida dada.
EnemyInfo enemigo(uint16_t id, uint16_t vida, bool vivo = true) {
    return EnemyInfo{id, EnemyType::ORC, Position{1, 1}, vivo, vida, 100};
}

// Una partida dentro de la mazmorra, nivel 0, con la entrada terminada.
GameState partida_en_la_mina() {
    GameState partida(YO);
    const ZoneId cueva{ZoneKind::CAVE, 0};
    partida.update(ZoneEvent{Zone(ZoneKind::CAVE, 10, 10)});
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, cueva, 0});
    partida.update(PlayerStatusEvent{100, 100, 100, 100});
    return partida;
}

AnimalInfo animal(uint16_t id, AnimalKind tipo, bool producto) {
    return AnimalInfo{id, tipo, Position{1, 1}, producto};
}

SoilUpdatedEvent baldosa(bool arada, bool cultivo, bool agua, bool listo = false) {
    return SoilUpdatedEvent{{3, 4}, arada, cultivo, agua, listo, CropType::GREEN_ONION};
}

PlayerMovedEvent paso(PlayerId id, int16_t x, int16_t y, ZoneId zona = ZoneId{ZoneKind::FARM}) {
    return PlayerMovedEvent{id, Position{x, y}, zona};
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
    for (const SoundEffect efecto: TODOS_LOS_EFECTOS) {
        ASSERT_GE(effect_variants(efecto), 1);
        for (int variante = 0; variante < effect_variants(efecto); ++variante) {
            EXPECT_NO_THROW(resource(effect_file(efecto, variante)))
                    << effect_file(efecto, variante);
        }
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

// La pala no tiene sonido propio: suena cuando la tierra queda arada.
TEST(AudioTracks, TheShovelHasNoOwnSoundYet) {
    EXPECT_EQ(tool_sound(CharacterAnimation::DIG), std::nullopt);
}

// El pico y la espada suenan siempre que se usan, como la regadera.
TEST(AudioTracks, MiningAndAttackingSound) {
    EXPECT_EQ(tool_sound(CharacterAnimation::MINING), SoundEffect::MINE);
    EXPECT_EQ(tool_sound(CharacterAnimation::ATTACK), SoundEffect::SWORD);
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

TEST(AudioTracks, PlantingSounds) {
    GameState partida = partida_en_la_granja();
    partida.update(baldosa(true, false, false));
    EXPECT_EQ(sound_for(partida, baldosa(true, true, true)), SoundEffect::PLANT);
}

TEST(AudioTracks, HarvestingSounds) {
    GameState partida = partida_en_la_granja();
    partida.update(baldosa(true, true, false, true));  // Listo para cosechar.
    EXPECT_EQ(sound_for(partida, baldosa(true, false, false)), SoundEffect::HARVEST);
}

// La frutilla queda plantada después de cosecharla: también suena.
TEST(AudioTracks, HarvestingACropThatRegrowsSounds) {
    GameState partida = partida_en_la_granja();
    partida.update(baldosa(true, true, false, true));
    EXPECT_EQ(sound_for(partida, baldosa(true, true, false, false)), SoundEffect::HARVEST);
}

// Que un cultivo quede listo (al empezar el día) no es cosechar.
TEST(AudioTracks, GrowingIsSilent) {
    GameState partida = partida_en_la_granja();
    partida.update(baldosa(true, true, false, false));
    EXPECT_EQ(sound_for(partida, baldosa(true, true, true, true)), std::nullopt);
}

TEST(AudioTracks, MyStepsSoundOnTheGround) {
    const GameState partida = partida_en_la_granja();
    EXPECT_EQ(sound_for(partida, paso(YO, 2, 1)), SoundEffect::STEP_SOFT);
}

TEST(AudioTracks, StepsInTheCaveSoundOnStone) {
    GameState partida(YO);
    const ZoneId cueva{ZoneKind::CAVE, 0};
    partida.update(ZoneEvent{Zone(ZoneKind::CAVE, 10, 10)});
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, cueva, 0});
    partida.update(PlayerStatusEvent{100, 100, 100, 100});
    EXPECT_EQ(sound_for(partida, paso(YO, 2, 1, cueva)), SoundEffect::STEP_STONE);
}

// Solo suenan mis pasos, y solo si de verdad me moví a otra baldosa de la zona.
TEST(AudioTracks, OnlyMyRealStepsSound) {
    const GameState partida = partida_en_la_granja();
    EXPECT_EQ(sound_for(partida, paso(YO + 1, 2, 1)), std::nullopt);  // Otro jugador.
    EXPECT_EQ(sound_for(partida, paso(YO, 1, 1)), std::nullopt);      // No se movió.
    EXPECT_EQ(sound_for(partida, paso(YO, 0, 0, ZoneId{ZoneKind::TOWN})),
              std::nullopt);  // Cambió de zona.
}

// Los pasos tienen pie izquierdo y derecho; los demás efectos, un solo archivo.
TEST(AudioTracks, StepsAlternateBetweenSeveralFiles) {
    EXPECT_GT(effect_variants(SoundEffect::STEP_SOFT), 1);
    EXPECT_NE(effect_file(SoundEffect::STEP_SOFT, 0), effect_file(SoundEffect::STEP_SOFT, 1));
    EXPECT_EQ(effect_variants(SoundEffect::TILL), 1);
}

TEST(AudioTracks, TheEndOfTheDaySounds) {
    const GameState partida = partida_en_la_granja();
    EXPECT_EQ(sound_for(partida, DayEndedEvent{1, DayEndReason::CLOCK}), SoundEffect::DAY_END);
}

// Los pasos suenan más bajo que el resto; los demás, como el archivo.
TEST(AudioTracks, StepsAreQuieter) {
    EXPECT_LT(effect_volume(SoundEffect::STEP_SOFT), effect_volume(SoundEffect::TILL));
    EXPECT_EQ(effect_volume(SoundEffect::STEP_STONE), effect_volume(SoundEffect::STEP_SOFT));
    EXPECT_EQ(effect_volume(SoundEffect::DAY_END), 100);
}

// --- Mazmorra ---

TEST(AudioTracks, AHurtEnemySounds) {
    GameState partida = partida_en_la_mina();
    partida.update(EnemiesEvent{0, {enemigo(1, 100)}});
    EXPECT_EQ(sound_for(partida, EnemiesEvent{0, {enemigo(1, 60)}}), SoundEffect::ENEMY_HIT);
}

TEST(AudioTracks, ADeadEnemySounds) {
    GameState partida = partida_en_la_mina();
    partida.update(EnemiesEvent{0, {enemigo(1, 10)}});
    EXPECT_EQ(sound_for(partida, EnemiesEvent{0, {enemigo(1, 0, false)}}), SoundEffect::ENEMY_HIT);
}

// Un enemigo que recién aparece no es que lo lastimaron.
TEST(AudioTracks, ANewEnemyIsSilent) {
    const GameState partida = partida_en_la_mina();
    EXPECT_EQ(sound_for(partida, EnemiesEvent{0, {enemigo(1, 100)}}), std::nullopt);
}

// Desde otro nivel de la mazmorra no se escucha.
TEST(AudioTracks, EnemiesInAnotherLevelAreSilent) {
    GameState partida = partida_en_la_mina();
    partida.update(EnemiesEvent{0, {enemigo(1, 100)}});
    EXPECT_EQ(sound_for(partida, EnemiesEvent{1, {enemigo(2, 0, false)}}), std::nullopt);
}

TEST(AudioTracks, OpeningAChestSounds) {
    const GameState partida = partida_en_la_granja();
    EXPECT_EQ(sound_for(partida, ChestContentsEvent{{}}), SoundEffect::CHEST_OPEN);
}

// Mover cosas dentro del cofre no es abrirlo.
TEST(AudioTracks, MovingItemsInAnOpenChestIsSilent) {
    GameState partida = partida_en_la_granja();
    partida.update(ChestContentsEvent{{}});
    EXPECT_EQ(sound_for(partida, ChestContentsEvent{{}}), std::nullopt);
}

TEST(AudioTracks, OpeningAMineChestSounds) {
    GameState partida = partida_en_la_mina();
    partida.update(MineChestsEvent{0, {MineChestInfo{{3, 3}, false}}});
    EXPECT_EQ(sound_for(partida, MineChestsEvent{0, {MineChestInfo{{3, 3}, true}}}),
              SoundEffect::CHEST_OPEN);
}

// Al entrar al nivel llegan los cofres que ya estaban abiertos: no se abrieron ahora.
TEST(AudioTracks, EnteringALevelWithOpenedChestsIsSilent) {
    const GameState partida = partida_en_la_mina();
    EXPECT_EQ(sound_for(partida, MineChestsEvent{0, {MineChestInfo{{3, 3}, true}}}), std::nullopt);
}

// --- Oro, animales y desmayo ---

TEST(AudioTracks, GainingGoldSounds) {
    const GameState partida = partida_en_la_granja();
    EXPECT_EQ(sound_for(partida, PlayerStatusEvent{100, 100, 100, 100, 50}), SoundEffect::COIN);
}

// Gastar oro (comprar) no suena a monedas ganadas.
TEST(AudioTracks, SpendingGoldIsSilent) {
    GameState partida = partida_en_la_granja();
    partida.update(PlayerStatusEvent{100, 100, 100, 100, 50});
    EXPECT_EQ(sound_for(partida, PlayerStatusEvent{100, 100, 100, 100, 30}), std::nullopt);
}

TEST(AudioTracks, MilkingACowSounds) {
    GameState partida = partida_en_la_granja();
    partida.update(AnimalsEvent{{animal(1, AnimalKind::COW, true)}});
    EXPECT_EQ(sound_for(partida, AnimalsEvent{{animal(1, AnimalKind::COW, false)}}),
              SoundEffect::MILK);
}

TEST(AudioTracks, CollectingEggsSounds) {
    GameState partida = partida_en_la_granja();
    partida.update(AnimalsEvent{{animal(1, AnimalKind::CHICKEN, true)}});
    EXPECT_EQ(sound_for(partida, AnimalsEvent{{animal(1, AnimalKind::CHICKEN, false)}}),
              SoundEffect::EGG);
}

// Que un animal todavía no tenga producto no es que lo recolectaron.
TEST(AudioTracks, AnAnimalWithoutProductIsSilent) {
    GameState partida = partida_en_la_granja();
    partida.update(AnimalsEvent{{animal(1, AnimalKind::COW, false)}});
    EXPECT_EQ(sound_for(partida, AnimalsEvent{{animal(1, AnimalKind::COW, false)}}), std::nullopt);
}

TEST(AudioTracks, FaintingSounds) {
    const GameState partida = partida_en_la_granja();
    EXPECT_EQ(sound_for(partida, PlayerConditionEvent{YO, PlayerCondition::UNCONSCIOUS}),
              SoundEffect::FAINT);
}

// Que otro jugador se desmaye no suena para mí.
TEST(AudioTracks, OtherPlayersFaintingIsSilent) {
    const GameState partida = partida_en_la_granja();
    EXPECT_EQ(sound_for(partida, PlayerConditionEvent{YO + 1, PlayerCondition::UNCONSCIOUS}),
              std::nullopt);
}

// Recuperarse (despertar) no es desmayarse.
TEST(AudioTracks, WakingUpIsSilent) {
    const GameState partida = partida_en_la_granja();
    EXPECT_EQ(sound_for(partida, PlayerConditionEvent{YO, PlayerCondition::AWAKE}), std::nullopt);
}
