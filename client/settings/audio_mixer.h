#ifndef AUDIO_MIXER_H
#define AUDIO_MIXER_H

#include "audio_settings.h"

// Aplica los volúmenes a SDL_mixer: el de la música y el de todos los canales
// de efectos. Toma efecto al instante, sin reiniciar nada. Si el dispositivo de
// audio todavía no está abierto, no hace nada.
// TODO: todavía no hay música ni efectos cargados, así que por ahora no se
// escucha la diferencia. Cuando se agreguen, hay que abrir el dispositivo de
// audio (SDL2pp::Mixer) y volver a llamar a esta función después de abrirlo.
void apply_audio_settings(const AudioSettings& audio);

#endif
