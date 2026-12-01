#include "audio_settings.h"

#include <algorithm>

void AudioSettings::set_music_volume(int volumen) {
    volumen_musica = std::clamp(volumen, 0, VOLUMEN_MAXIMO);
}

void AudioSettings::set_sound_volume(int volumen) {
    volumen_sonido = std::clamp(volumen, 0, VOLUMEN_MAXIMO);
}
