#include "client/hud/gift/gift_panel.h"

#include <gtest/gtest.h>

#include "client/game/game_state.h"
#include "common/map/map.h"
#include "common/messages/player_events.h"
#include "common/messages/types.h"

namespace {

constexpr int ANCHO = 640;
constexpr int ALTO = 640;
constexpr PlayerId YO = 1;
constexpr PlayerId OTRO = 2;
const ZoneId GRANJA{ZoneKind::FARM};

const GiftOfferedEvent REGALO{OTRO, "Ana", ItemType::POTATO, 3, ItemQuality::EXCELLENT};

}  // namespace

// --- El cartel ---

TEST(GiftPanel, SaysWhoAndWhat) {
    EXPECT_EQ(GiftPanel::title(REGALO), "Ana te quiere regalar:");
    EXPECT_EQ(GiftPanel::gift_text(REGALO), "papa (excelente) x3");
}

// Uno solo, sin calidad: solo el nombre.
TEST(GiftPanel, SingleItemWithoutQuality) {
    const GiftOfferedEvent cofre{OTRO, "Ana", ItemType::CHEST, 1, ItemQuality::NONE};
    EXPECT_EQ(GiftPanel::gift_text(cofre), "cofre");
}

TEST(GiftPanel, ButtonsAreInsideThePanelAndApart) {
    const GiftPanel panel(ANCHO, ALTO);
    const PanelRect& aceptar = panel.get_accept_button();
    const PanelRect& rechazar = panel.get_reject_button();
    EXPECT_TRUE(panel.is_accept_button(aceptar.x + 1, aceptar.y + 1));
    EXPECT_FALSE(panel.is_reject_button(aceptar.x + 1, aceptar.y + 1));
    EXPECT_TRUE(panel.is_reject_button(rechazar.x + 1, rechazar.y + 1));
    EXPECT_GE(aceptar.x, panel.get_panel().x);
    EXPECT_LE(rechazar.x + rechazar.ancho, panel.get_panel().x + panel.get_panel().ancho);
}

// --- El regalo en el GameState ---

TEST(GiftPanel, OfferOpensAndAnswerCloses) {
    GameState partida(YO);
    EXPECT_FALSE(partida.get_gift_offer().has_value());
    partida.update(REGALO);
    ASSERT_TRUE(partida.get_gift_offer().has_value());
    EXPECT_EQ(partida.get_gift_offer()->from_name, "Ana");
    partida.answer_gift();
    EXPECT_FALSE(partida.get_gift_offer().has_value());
}

// Si el que regalaba se fue, el server cierra el cartel.
TEST(GiftPanel, ServerCanCloseTheOffer) {
    GameState partida(YO);
    partida.update(REGALO);
    partida.update(GiftClosedEvent{});
    EXPECT_FALSE(partida.get_gift_offer().has_value());
}

// Para regalarle, hay que hacer click sobre otro jugador de mi zona.
TEST(GiftPanel, FindsTheOtherPlayerOnATile) {
    GameState partida(YO);
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, GRANJA, 0});
    partida.update(PlayerJoinedEvent{OTRO, Position{2, 1}, GRANJA, 0});
    EXPECT_EQ(partida.other_player_at({2, 1}), std::optional<PlayerId>(OTRO));
    EXPECT_FALSE(partida.other_player_at({1, 1}).has_value());  // Yo no cuento.
    EXPECT_FALSE(partida.other_player_at({3, 1}).has_value());

    partida.update(PlayerMovedEvent{OTRO, Position{2, 1}, ZoneId{ZoneKind::TOWN}});
    EXPECT_FALSE(partida.other_player_at({2, 1}).has_value());  // Está en otra zona.
}
