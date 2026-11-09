#ifndef AUDIO_SETTINGS_H
#define AUDIO_SETTINGS_H

// Volúmenes de la música y de los efectos de sonido, de 0 a 100.
// Solo guarda los valores; los aplica en SDL_mixer la función
// apply_audio_settings (ver audio_mixer.h). Así esta clase se puede testear
// sin SDL.
// TODO: guardar los volúmenes en ~/.config/stardew-taller/client.toml (con
// toml++) para que se mantengan al reiniciar el juego. Hoy arrancan siempre en
// VOLUMEN_INICIAL.
class AudioSettings {
    int volumen_musica = VOLUMEN_INICIAL;
    int volumen_sonido = VOLUMEN_INICIAL;

public:
    static constexpr int VOLUMEN_MAXIMO = 100;
    static constexpr int VOLUMEN_INICIAL = 50;

    // Los valores fuera de [0, VOLUMEN_MAXIMO] se recortan a ese rango.
    void set_music_volume(int volumen);
    void set_sound_volume(int volumen);

    int get_music_volume() const { return volumen_musica; }
    int get_sound_volume() const { return volumen_sonido; }
};

#endif
