#ifndef AUDIO_MIXER_H
#define AUDIO_MIXER_H

#include "audio_settings.h"

// Aplica los volúmenes a SDL_mixer: el de la música y el de todos los canales
// de efectos. Toma efecto al instante, sin reiniciar nada. Si el dispositivo de
// audio todavía no está abierto, no hace nada. La usa AudioPlayer, que abre el
// dispositivo.
void apply_audio_settings(const AudioSettings& audio);

#endif
