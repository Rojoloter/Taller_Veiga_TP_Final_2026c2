#ifndef AUDIO_PLAYER_H
#define AUDIO_PLAYER_H

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include <SDL2pp/SDL2pp.hh>

#include "../render/sdl_subsystem.h"
#include "../settings/audio_settings.h"

#include "audio_tracks.h"

// Reproduce la música y los efectos del juego, con los volúmenes del panel de
// configuración. Vive durante todo el cliente: arranca con la música del lobby
// y sigue sonando en la partida.
//
// Al cambiar de música, la que suena se apaga de a poco (fade) y después
// entra la nueva: hay que llamar a update() en cada frame para que arranque.
//
// Si la compu no tiene audio (o no se puede abrir), el juego sigue sin sonido:
// todos los métodos pasan a no hacer nada.
class AudioPlayer {
    static constexpr int FRECUENCIA = 44100;
    static constexpr int CANALES = 2;  // estéreo
    static constexpr int TAM_BUFFER = 1024;
    static constexpr int FADE_SALIDA_MS = 600;
    static constexpr int FADE_ENTRADA_MS = 900;

    AudioSettings ajustes;
    // Lo de SDL va en unique_ptr para poder seguir sin audio si falla.
    std::unique_ptr<SdlSubsystem> subsistema;
    std::unique_ptr<SDL2pp::SDLMixer> formatos;
    std::unique_ptr<SDL2pp::Mixer> mixer;
    // Cada archivo se carga la primera vez que se usa.
    std::map<MusicTrack, SDL2pp::Music> musicas;
    // Cada versión de un efecto (ver effect_variants) es un archivo aparte.
    std::map<std::pair<SoundEffect, int>, SDL2pp::Chunk> efectos;
    // La próxima versión que suena de cada efecto: se van alternando.
    std::map<SoundEffect, int> proxima_variante;

    std::optional<MusicTrack> actual;     // La que suena (o la que va a sonar).
    std::optional<MusicTrack> pendiente;  // Espera a que termine el fade de la anterior.

    SDL2pp::Music& load(MusicTrack pista);
    SDL2pp::Chunk& load(SoundEffect efecto, int variante);
    void start(MusicTrack pista);

public:
    AudioPlayer();
    ~AudioPlayer();

    // Los volúmenes que se modifican desde el panel de configuración.
    AudioSettings& settings() { return ajustes; }
    // Aplica los volúmenes de settings() (después de cambiarlos).
    void apply_volumes();

    // Pasa a esa música (en loop). Si ya es la que suena, no hace nada.
    void play_music(MusicTrack pista);
    // Arranca la música pendiente cuando terminó el fade de la anterior.
    void update();
    void play_effect(SoundEffect efecto);

    AudioPlayer(const AudioPlayer&) = delete;
    AudioPlayer& operator=(const AudioPlayer&) = delete;
};

#endif
