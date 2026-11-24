#include "server/cheat_handler.h"

#include <algorithm>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "server/game_logic/farm/crop_factory.h"
#include "tests/test_maps.h"

namespace {

struct OnePlayerGame {
    Game game{"test", 1, test_map()};
    CheatHandler cheats{game};
    OnePlayerGame() { game.add_player(1); }
};

const ChatMessageEvent& first_message(const std::vector<TargetedEvent>& events) {
    return std::get<ChatMessageEvent>(events.at(0).event);
}

template <typename T>
bool has_event(const std::vector<TargetedEvent>& events) {
    for (const TargetedEvent& targeted: events) {
        if (std::holds_alternative<T>(targeted.event)) {
            return true;
        }
    }
    return false;
}

}  // namespace

// /cheat solo: la lista de cheats, uno por línea, solo para quien la pidió.
TEST(CheatHandlerTest, WithoutArgumentsListsTheCheats) {
    OnePlayerGame g;
    const std::vector<TargetedEvent> events = g.cheats.handle(1, "");
    ASSERT_GT(events.size(), 5u);
    for (const TargetedEvent& evento: events) {
        EXPECT_EQ(evento.recipient, std::optional<PlayerId>(1));
        EXPECT_EQ(std::get<ChatMessageEvent>(evento.event).kind, ChatKind::SYSTEM);
    }
    const auto menciona = [&events](const std::string& cheat) {
        return std::any_of(events.begin(), events.end(), [&cheat](const TargetedEvent& e) {
            return std::get<ChatMessageEvent>(e.event).text.find(cheat) != std::string::npos;
        });
    };
    for (const std::string cheat:
         {"/cheat vida", "/cheat energia", "/cheat oro", "/cheat regar", "/cheat set todos"}) {
        EXPECT_TRUE(menciona(cheat)) << cheat;
    }
}

TEST(CheatHandlerTest, UnknownCheatListsTheCheats) {
    OnePlayerGame g;
    EXPECT_EQ(first_message(g.cheats.handle(1, "volar")).kind, ChatKind::SYSTEM);
}

// --- Vida y energía ---

TEST(CheatHandlerTest, SetsHealth) {
    OnePlayerGame g;
    const std::vector<TargetedEvent> events = g.cheats.handle(1, "vida 10");
    EXPECT_EQ(g.game.get_status(1).health, 10);
    EXPECT_TRUE(has_event<PlayerStatusEvent>(events));  // el cliente se entera
}

TEST(CheatHandlerTest, HealthCanGoAboveTheMax) {
    OnePlayerGame g;
    g.cheats.handle(1, "vida 500");
    EXPECT_EQ(g.game.get_status(1).health, 500);
}

TEST(CheatHandlerTest, ZeroEnergyFaints) {
    OnePlayerGame g;
    g.cheats.handle(1, "energia 0");
    EXPECT_FALSE(g.game.can_act(1));
}

// Los cheats andan desmayado: sirven para salir de ahí.
TEST(CheatHandlerTest, CheatsWorkWhileUnconscious) {
    OnePlayerGame g;
    g.cheats.handle(1, "energia 0");
    g.cheats.handle(1, "energia 50");
    EXPECT_TRUE(g.game.can_act(1));
}

TEST(CheatHandlerTest, InvalidValuesChangeNothing) {
    OnePlayerGame g;
    const uint16_t before = g.game.get_status(1).health;
    EXPECT_EQ(first_message(g.cheats.handle(1, "vida abc")).kind, ChatKind::SYSTEM);
    EXPECT_EQ(first_message(g.cheats.handle(1, "vida -5")).kind, ChatKind::SYSTEM);
    EXPECT_EQ(g.game.get_status(1).health, before);
}

// --- Oro ---

TEST(CheatHandlerTest, AddsAndRemovesGold) {
    OnePlayerGame g;
    const uint32_t before = g.game.get_status(1).gold;
    g.cheats.handle(1, "oro 1000");
    EXPECT_EQ(g.game.get_status(1).gold, before + 1000);
    g.cheats.handle(1, "oro -999999");  // más de lo que tiene: queda en 0
    EXPECT_EQ(g.game.get_status(1).gold, 0u);
}

// --- Cultivos ---

TEST(CheatHandlerTest, WatersEveryCropThatNeedsIt) {
    OnePlayerGame g;
    Farm& farm = g.game.get_farm();
    const Position tile{SPAWN_X + 1, SPAWN_Y};
    farm.treat_soil_block(tile.x, tile.y);
    farm.plant_crop(tile.x, tile.y, make_crop(CropType::POTATO));
    for (int i = 0; i < 2000 && !farm.needs_watering(tile.x, tile.y); ++i) {
        farm.add_time(60);
    }
    ASSERT_TRUE(farm.needs_watering(tile.x, tile.y));

    const std::vector<TargetedEvent> events = g.cheats.handle(1, "regar");

    EXPECT_FALSE(farm.needs_watering(tile.x, tile.y));
    ASSERT_EQ(events.size(), 2u);                   // el aviso y la baldosa
    EXPECT_FALSE(events[1].recipient.has_value());  // la tierra la ven todos
    EXPECT_NE(std::get_if<SoilUpdatedEvent>(&events[1].event), nullptr);
}

// --- Centro comunitario ---

TEST(CheatHandlerTest, CompletesOneCommunitySet) {
    OnePlayerGame g;
    g.cheats.handle(1, "set metales");
    const CommunityCenter& centro = g.game.get_community_center();
    EXPECT_TRUE(centro.is_set_complete(CommunitySetType::MINERALS));
    EXPECT_FALSE(centro.is_set_complete(CommunitySetType::CROPS));
}

TEST(CheatHandlerTest, CompletesEveryCommunitySet) {
    OnePlayerGame g;
    g.cheats.handle(1, "set todos");
    EXPECT_TRUE(g.game.get_community_center().is_complete());
}

TEST(CheatHandlerTest, UnknownSetExplainsTheNames) {
    OnePlayerGame g;
    const auto eventos = g.cheats.handle(1, "set pizza");
    ASSERT_EQ(eventos.size(), 1u);
    const auto& texto = std::get<ChatMessageEvent>(eventos[0].event).text;
    EXPECT_NE(texto.find("cultivos|metales"), std::string::npos);
    EXPECT_FALSE(g.game.get_community_center().is_set_complete(CommunitySetType::CROPS));
}
