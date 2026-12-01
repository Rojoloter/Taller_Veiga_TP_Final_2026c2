#include "audio_mixer.h"

#include <SDL_mixer.h>

namespace {

// SDL_mixer usa volúmenes de 0 a MIX_MAX_VOLUME (128).
int to_mixer_volume(int volumen) {
    return volumen * MIX_MAX_VOLUME / AudioSettings::VOLUMEN_MAXIMO;
}

}  // namespace

void apply_audio_settings(const AudioSettings& audio) {
    // Sin el dispositivo de audio abierto no hay canales, y Mix_Volume(-1, ...)
    // divide por la cantidad de canales: con 0, el programa se cae (SIGFPE).
    // Los volúmenes igual quedan guardados en `audio` para cuando se abra.
    if (Mix_QuerySpec(nullptr, nullptr, nullptr) == 0) {
        return;
    }
    Mix_VolumeMusic(to_mixer_volume(audio.get_music_volume()));
    Mix_Volume(-1, to_mixer_volume(audio.get_sound_volume()));  // -1: todos los canales
}
