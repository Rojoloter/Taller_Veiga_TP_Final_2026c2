#include "client/lobby/local_games.h"

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "common/messages/lobby.h"

namespace {

// Un archivo en una carpeta temporal propia del test, que se borra al terminar.
struct TempFile {
    std::filesystem::path carpeta;
    std::string ruta;

    explicit TempFile(const std::string& nombre):
            carpeta(std::filesystem::temp_directory_path() / ("taller_local_games_" + nombre)),
            ruta((carpeta / "sub" / "partidas.json").string()) {
        std::filesystem::remove_all(carpeta);
    }
    ~TempFile() { std::filesystem::remove_all(carpeta); }
};

}  // namespace

// Sin archivo (nunca entré a ninguna partida): la lista está vacía.
TEST(LocalGames, StartsEmpty) {
    const TempFile archivo("vacio");
    EXPECT_TRUE(LocalGames(archivo.ruta).load().empty());
}

// Lo anotado se lee en otra vez (otro LocalGames, como al abrir el juego de nuevo),
// de la última en la que entré a la más vieja. Crea la carpeta si no está.
TEST(LocalGames, RemembersTheGamesIWasIn) {
    const TempFile archivo("anotar");
    LocalGames(archivo.ruta).remember({"ABC123", "Santi"});
    LocalGames(archivo.ruta).remember({"XYZ789", "Santi"});

    const std::vector<SavedGameQuery> partidas = LocalGames(archivo.ruta).load();
    ASSERT_EQ(partidas.size(), 2u);
    EXPECT_EQ(partidas[0].inv_code, "XYZ789");
    EXPECT_EQ(partidas[1].inv_code, "ABC123");
    EXPECT_EQ(partidas[1].player_name, "Santi");
}

// Volver a entrar a una no la repite: la sube al principio. Otro personaje en
// la misma partida es otra entrada.
TEST(LocalGames, EnteringAgainMovesItFirst) {
    const TempFile archivo("repetir");
    const LocalGames mias(archivo.ruta);
    mias.remember({"ABC123", "Santi"});
    mias.remember({"XYZ789", "Santi"});
    mias.remember({"ABC123", "Santi"});
    mias.remember({"ABC123", "Otro"});

    const std::vector<SavedGameQuery> partidas = mias.load();
    ASSERT_EQ(partidas.size(), 3u);
    EXPECT_EQ(partidas[0].player_name, "Otro");
    EXPECT_EQ(partidas[1].inv_code, "ABC123");
    EXPECT_EQ(partidas[2].inv_code, "XYZ789");
}

// Las que el server dijo que ya no existen se borran.
TEST(LocalGames, ForgetsTheGamesThatNoLongerExist) {
    const TempFile archivo("olvidar");
    const LocalGames mias(archivo.ruta);
    mias.remember({"BORRAD", "Santi"});
    mias.remember({"ABC123", "Santi"});

    mias.keep_only({SavedGameInfo{"ABC123", "Mi granja", "Santi", 0, false}});

    const std::vector<SavedGameQuery> partidas = mias.load();
    ASSERT_EQ(partidas.size(), 1u);
    EXPECT_EQ(partidas[0].inv_code, "ABC123");
}

// Un archivo roto no es un error: se empieza de cero.
TEST(LocalGames, BrokenFileIsEmpty) {
    const TempFile archivo("roto");
    std::filesystem::create_directories(std::filesystem::path(archivo.ruta).parent_path());
    std::ofstream(archivo.ruta) << "{esto no es json";
    EXPECT_TRUE(LocalGames(archivo.ruta).load().empty());
}

// Sin ruta (no hay HOME) no se guarda nada, y no falla.
TEST(LocalGames, WithoutAPathNothingIsSaved) {
    const LocalGames mias("");
    mias.remember({"ABC123", "Santi"});
    EXPECT_TRUE(mias.load().empty());
}
