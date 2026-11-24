#include "server/game_manager.h"

#include <algorithm>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "common/message.h"
#include "common/queue.h"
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
