#include "server/match/game_manager.h"

#include <algorithm>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "common/messages/events.h"
#include "common/messages/lobby.h"
#include "common/threads/queue.h"
#include "server/server_error.h"

// Lista los mapas de la carpeta de assets (es una carpeta: no se busca con
// resource(), que es solo para archivos).
TEST(GameManager, ListsTheMapsOfTheAssetsFolder) {
    const GameManager manager(4);
    const std::vector<std::string> mapas = manager.list_maps();
    EXPECT_NE(std::find(mapas.begin(), mapas.end(), "default"), mapas.end());
    EXPECT_TRUE(std::is_sorted(mapas.begin(), mapas.end()));
}

// Solo se puede crear una partida con un mapa de la lista: ni uno que no está
// ni una ruta armada a mano.
TEST(GameManager, CreatingWithAnUnknownMapFails) {
    GameManager manager(4);
    Queue<ServerMessage> eventos;
    EXPECT_THROW(manager.create_game("partida", "jugador", 0, "no_existe", eventos),
                 InvalidMapError);
    EXPECT_THROW(manager.create_game("partida", "jugador", 0, "../config/server", eventos),
                 InvalidMapError);
}

// Una partida abierta (que todavía no terminó ningún día, así que no tiene
// guardado) existe para quien estuvo en ella: con su nombre, su peinado y sin
// ser multijugador. Las que no existen, o sin ese personaje, no vienen.
TEST(GameManager, AnswersOnlyForTheGamesItIsAskedAbout) {
    // La cola va antes que el manager: se destruye después de que frena la partida.
    Queue<ServerMessage> eventos;
    GameManager manager(4);
    const JoinResult creada = manager.create_game("Mi granja", "Santi", 3, "", eventos);
    const std::string codigo = creada.match.get_code();

    const std::vector<SavedGameInfo> partidas = manager.list_saved_games(
            {{"ZZZZZ9", "Santi"}, {codigo, "Otro"}, {codigo, "Santi"}, {"../x", "Santi"}});

    ASSERT_EQ(partidas.size(), 1u);
    EXPECT_EQ(partidas[0].inv_code, codigo);
    EXPECT_EQ(partidas[0].game_name, "Mi granja");
    EXPECT_EQ(partidas[0].player_name, "Santi");
    EXPECT_EQ(partidas[0].hairstyle, 3);
    EXPECT_FALSE(partidas[0].multiplayer);
}
