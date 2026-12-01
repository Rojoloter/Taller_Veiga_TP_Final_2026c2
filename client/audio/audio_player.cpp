#include "audio_player.h"

#include <iostream>

#include <SDL_mixer.h>

#include "../../common/resources_path.h"
#include "../settings/audio_mixer.h"
#include "../settings/client_config.h"

AudioPlayer::AudioPlayer() {
    // Los volúmenes de la vez anterior (o los iniciales de config/client.toml).
    try {
        load_audio_settings(ajustes, config_file("client.toml"));
    } catch (const std::exception& e) {
        std::cerr << "Volúmenes iniciales: " << e.what() << std::endl;
    }
    try {
        subsistema = std::make_unique<SdlSubsystem>(SDL_INIT_AUDIO);
        formatos = std::make_unique<SDL2pp::SDLMixer>(MIX_INIT_OGG);
        mixer = std::make_unique<SDL2pp::Mixer>(FRECUENCIA, MIX_DEFAULT_FORMAT, CANALES,
                                                TAM_BUFFER);
        apply_volumes();
    } catch (const std::exception& e) {
        std::cerr << "Sin audio: " << e.what() << std::endl;
        mixer.reset();
        formatos.reset();
        subsistema.reset();
    }
}

AudioPlayer::~AudioPlayer() {
    // Se guardan los volúmenes para la próxima vez.
    if (!user_config_dir().empty() &&
        !save_audio_settings(ajustes, user_config_dir() + "client.toml")) {
        std::cerr << "No se pudieron guardar los volúmenes en " << user_config_dir() << std::endl;
    }
    if (mixer) {
        mixer->HaltMusic();
        mixer->HaltChannel(-1);
    }
    // Primero los sonidos, después el dispositivo y por último el subsistema.
    efectos.clear();
    musicas.clear();
    mixer.reset();
    formatos.reset();
    subsistema.reset();
}

void AudioPlayer::apply_volumes() {
    if (mixer) {
        apply_audio_settings(ajustes);
    }
}

SDL2pp::Music& AudioPlayer::load(MusicTrack pista) {
    auto it = musicas.find(pista);
    if (it == musicas.end()) {
        it = musicas.emplace(pista, SDL2pp::Music(resource(music_file(pista)))).first;
    }
    return it->second;
}

SDL2pp::Chunk& AudioPlayer::load(SoundEffect efecto, int variante) {
    const auto clave = std::make_pair(efecto, variante);
    auto it = efectos.find(clave);
    if (it == efectos.end()) {
        it = efectos.emplace(clave, SDL2pp::Chunk(resource(effect_file(efecto, variante)))).first;
        it->second.SetVolume(effect_volume(efecto) * MIX_MAX_VOLUME / 100);
    }
    return it->second;
}

void AudioPlayer::play_music(MusicTrack pista) {
    if (!mixer || actual == pista) {
        return;
    }
    actual = pista;
    if (Mix_PlayingMusic()) {
        // Se apaga de a poco: la nueva arranca en update() cuando termine.
        mixer->FadeOutMusic(FADE_SALIDA_MS);
        pendiente = pista;
    } else {
        start(pista);
    }
}

void AudioPlayer::update() {
    if (mixer && pendiente && !Mix_PlayingMusic()) {
        start(*pendiente);
        pendiente.reset();
    }
}

void AudioPlayer::start(MusicTrack pista) {
    try {
        mixer->FadeInMusic(load(pista), -1, FADE_ENTRADA_MS);  // -1: en loop
    } catch (const std::exception& e) {
        // Un archivo que falta o no se puede leer no corta el juego.
        std::cerr << "No se pudo reproducir la música: " << e.what() << std::endl;
    }
}

void AudioPlayer::play_effect(SoundEffect efecto) {
    if (!mixer) {
        return;
    }
    int& variante = proxima_variante[efecto];
    const int esta = variante;
    variante = (variante + 1) % effect_variants(efecto);
    try {
        mixer->PlayChannel(-1, load(efecto, esta));  // -1: el primer canal libre
    } catch (const std::exception& e) {
        std::cerr << "No se pudo reproducir el sonido: " << e.what() << std::endl;
    }
}
