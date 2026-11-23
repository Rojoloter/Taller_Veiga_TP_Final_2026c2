#ifndef CLIENT_CONFIG_H
#define CLIENT_CONFIG_H

#include <string>

#include "audio_settings.h"

// Lee y guarda client.toml (los volúmenes). A diferencia de server.toml, un
// archivo que falta o tiene un valor raro no impide jugar: se usan los
// volúmenes iniciales.

// Carga los volúmenes de `ruta` en `audio`. Devuelve false (y deja `audio`
// como estaba) si no se pudo leer el archivo; un volumen que falta o no es un
// número queda como estaba, y uno fuera de 0-100 se recorta.
bool load_audio_settings(AudioSettings& audio, const std::string& ruta);

// Escribe los volúmenes en `ruta`, creando la carpeta si hace falta. Devuelve
// false si no se pudo.
bool save_audio_settings(const AudioSettings& audio, const std::string& ruta);

#endif
