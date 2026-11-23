#include "client_config.h"

#include <filesystem>
#include <fstream>
#include <optional>

#include <toml++/toml.hpp>

bool load_audio_settings(AudioSettings& audio, const std::string& ruta) {
    toml::table tabla;
    try {
        tabla = toml::parse_file(ruta);
    } catch (const toml::parse_error&) {
        return false;
    }
    if (const std::optional<int64_t> musica = tabla["audio"]["volumen_musica"].value<int64_t>()) {
        audio.set_music_volume(static_cast<int>(*musica));
    }
    if (const std::optional<int64_t> sonido = tabla["audio"]["volumen_sonido"].value<int64_t>()) {
        audio.set_sound_volume(static_cast<int>(*sonido));
    }
    return true;
}

bool save_audio_settings(const AudioSettings& audio, const std::string& ruta) {
    std::error_code error;
    const std::filesystem::path carpeta = std::filesystem::path(ruta).parent_path();
    if (!carpeta.empty()) {
        std::filesystem::create_directories(carpeta, error);
        if (error) {
            return false;
        }
    }
    std::ofstream archivo(ruta);
    if (!archivo) {
        return false;
    }
    // Se escribe a mano (y no con toml++) para mantener los comentarios del
    // archivo inicial (config/client.toml).
    archivo << "# Configuración del cliente.\n"
               "#\n"
               "# El juego reescribe este archivo cuando se cambian los volúmenes en el\n"
               "# panel de configuración (ESC), así se mantienen al volver a abrirlo.\n"
               "\n"
               "[audio]\n"
            << "volumen_musica = " << audio.get_music_volume() << "             # De 0 a 100.\n"
            << "volumen_sonido = " << audio.get_sound_volume() << "             # De 0 a 100.\n";
    return static_cast<bool>(archivo);
}
