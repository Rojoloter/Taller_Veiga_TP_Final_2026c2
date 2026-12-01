#include <chrono>
#include <optional>
#include <string>
#include <thread>
#include <variant>

#include <gtest/gtest.h>

#include "common/messages/events.h"
#include "common/messages/lobby.h"
#include "common/messages/types.h"
#include "server/match/match.h"
#include "server/persistance/game_serialize.h"
#include "tests/test_maps.h"

namespace {

// Una partida guardada con un personaje, "Santi", con el peinado 3. Sin abrir
// para otros jugadores.
MatchSaveData saved_match() {
    Game game{"Mi granja", 2, test_map()};
    game.add_player(0);
    return MatchSaveData{"ABC123", game.get_save_data(), {{"Santi", 0}}, {{"Santi", 3}}, false};
}

}  // namespace

// El peinado de cada personaje se guarda en el archivo y vuelve igual.
TEST(Persistence, HairstylesSurviveTheSaveFile) {
    const MatchSaveData leido =
            GameSerializer::match_from_json(GameSerializer::match_to_json(saved_match()));
    EXPECT_EQ(leido.code, "ABC123");
    EXPECT_EQ(leido.player_ids.at("Santi"), 0);
    EXPECT_EQ(leido.hairstyles.at("Santi"), 3);
}

// Los guardados de antes no tenían el peinado: se leen igual, con el primero.
TEST(Persistence, OldSavesWithoutHairstyleStillLoad) {
    nlohmann::json json = GameSerializer::match_to_json(saved_match());
    json.at("characters").at(0).erase("hairstyle");
    const MatchSaveData leido = GameSerializer::match_from_json(json);
    EXPECT_EQ(leido.hairstyles.at("Santi"), 0);
}

// Si la partida se abrió para otros, se guarda así y vuelve igual.
TEST(Persistence, MultiplayerSurvivesTheSaveFile) {
    MatchSaveData data = saved_match();
    data.multiplayer = true;
    const MatchSaveData leido =
            GameSerializer::match_from_json(GameSerializer::match_to_json(data));
    EXPECT_TRUE(leido.multiplayer);
}

// Los guardados de antes no tenían el flag: con un solo personaje, cerrada.
TEST(Persistence, OldSavesWithoutMultiplayerStillLoad) {
    nlohmann::json json = GameSerializer::match_to_json(saved_match());
    json.erase("multiplayer");
    const MatchSaveData leido = GameSerializer::match_from_json(json);
    EXPECT_FALSE(leido.multiplayer);
}

// Al retomar, el personaje vuelve con su peinado aunque el cliente mande otro:
// los demás lo ven con el que tenía.
TEST(Persistence, ResumedCharacterKeepsItsHairstyle) {
    Match match(saved_match());
    match.start();
    Queue<ServerMessage> eventos_santi;
    Queue<ServerMessage> eventos_matias;
    const JoinResult santi = match.add_player(eventos_santi, "Santi", 5);
    match.enable_multiplayer();
    match.add_player(eventos_matias, "Matias", 2);

    std::optional<HairstyleId> visto;
    for (int i = 0; i < 100 && !visto; ++i) {
        ServerMessage mensaje;
        while (!visto && eventos_matias.try_pop(mensaje)) {
            const auto* unido = std::get_if<PlayerJoinedEvent>(&mensaje);
            if (unido && unido->id == santi.id) {
                visto = unido->hairstyle;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    match.stop();
    match.join();
    ASSERT_TRUE(visto.has_value());
    EXPECT_EQ(*visto, 3);
}

// Lo que se muestra al retomar un personaje de una partida guardada.
TEST(Persistence, SavedGameInfoOfACharacter) {
    Match match(saved_match());
    const std::optional<SavedGameInfo> santi = match.get_saved_game_info("Santi");
    ASSERT_TRUE(santi.has_value());
    EXPECT_EQ(santi->inv_code, "ABC123");
    EXPECT_EQ(santi->game_name, "Mi granja");
    EXPECT_EQ(santi->hairstyle, 3);
    EXPECT_FALSE(santi->multiplayer);  // Todavía no se abrió.
    EXPECT_FALSE(match.get_saved_game_info("Otro").has_value());

    match.enable_multiplayer();  // Botón "Código Multiplayer".
    EXPECT_TRUE(match.get_saved_game_info("Santi")->multiplayer);
}
