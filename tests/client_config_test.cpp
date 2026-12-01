#include "client/settings/client_config.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#include <gtest/gtest.h>

namespace {

std::string temp_file(const std::string& nombre) {
    return (std::filesystem::temp_directory_path() / nombre).string();
}

}  // namespace

// Los volúmenes iniciales salen de config/client.toml del repo.
TEST(ClientConfigTest, LoadsTheInitialVolumes) {
    AudioSettings audio;
    ASSERT_TRUE(load_audio_settings(audio, std::string(REPO_CONFIG_DIR) + "client.toml"));
    EXPECT_EQ(audio.get_music_volume(), 70);
    EXPECT_EQ(audio.get_sound_volume(), 80);
}

// Lo que se guarda al cerrar es lo que se lee al volver a abrir.
TEST(ClientConfigTest, SavedVolumesAreLoadedBack) {
    const std::string ruta = temp_file("taller_client_test/client.toml");
    AudioSettings guardado;
    guardado.set_music_volume(15);
    guardado.set_sound_volume(95);
    ASSERT_TRUE(save_audio_settings(guardado, ruta));  // También crea la carpeta.

    AudioSettings leido;
    ASSERT_TRUE(load_audio_settings(leido, ruta));
    EXPECT_EQ(leido.get_music_volume(), 15);
    EXPECT_EQ(leido.get_sound_volume(), 95);
    std::filesystem::remove_all(std::filesystem::path(ruta).parent_path());
}

// Sin archivo, quedan los volúmenes de antes: el juego arranca igual.
TEST(ClientConfigTest, MissingFileKeepsTheVolumes) {
    AudioSettings audio;
    audio.set_music_volume(33);
    EXPECT_FALSE(load_audio_settings(audio, "/no/existe/client.toml"));
    EXPECT_EQ(audio.get_music_volume(), 33);
}

// Un volumen fuera de rango se recorta; uno que no es número se ignora.
TEST(ClientConfigTest, OddValuesDoNotBreakAnything) {
    const std::string ruta = temp_file("taller_client_raro.toml");
    std::ofstream(ruta) << "[audio]\nvolumen_musica = 500\nvolumen_sonido = \"fuerte\"\n";
    AudioSettings audio;
    audio.set_sound_volume(42);
    ASSERT_TRUE(load_audio_settings(audio, ruta));
    EXPECT_EQ(audio.get_music_volume(), AudioSettings::VOLUMEN_MAXIMO);
    EXPECT_EQ(audio.get_sound_volume(), 42);
    std::remove(ruta.c_str());
}
