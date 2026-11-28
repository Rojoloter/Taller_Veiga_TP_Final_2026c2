#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "common/map/map.h"
#include "common/messages/types.h"
#include "common/messages/world_events.h"
#include "server/handlers/market.h"
#include "tests/test_maps.h"

namespace {

// El mapa de prueba con Marnie al lado de la puerta del pueblo (29, 14).
Map map_with_marnie_at_the_gate() {
    Map map = test_map();
    if (const std::optional<MapObject> marnie = map.town.find_object(ObjectType::MARNIE)) {
        map.town.remove_object(marnie->x, marnie->y);
    }
    map.town.add_object({ObjectType::MARNIE, 28, 12});  // ocupa (28, 12) y (28, 13)
    return map;
}

// Lleva al jugador 1 a la puerta del pueblo, al lado de Marnie, con oro de sobra.
void walk_to_marnie(Game& game) {
    game.add_player(1);  // (4, 7) en la granja
    for (int i = 0; i < 9 - SPAWN_X; ++i) {
        game.move_player(1, Direction::RIGHT);  // hasta x = 9, la columna de la puerta
    }
    for (int i = 0; i < 2; ++i) {
        game.move_player(1, Direction::DOWN);  // el segundo paso lo lleva al pueblo
    }
    game.get_player(1).add_gold_coins(1000);
}

bool sent_to_everyone(const std::vector<TargetedEvent>& eventos) {
    for (const TargetedEvent& evento: eventos) {
        if (std::holds_alternative<AnimalsEvent>(evento.event)) {
            return !evento.recipient.has_value();
        }
    }
    return false;
}

}  // namespace

// Comprar o vender animales cambia la granja: se les avisa a todos.
TEST(MarketAnimals, TradesAreSentToEveryone) {
    Game game("test", 1, map_with_marnie_at_the_gate());
    Market market(game);
    walk_to_marnie(game);
    market.greet(1, ObjectType::MARNIE);

    EXPECT_TRUE(sent_to_everyone(market.handle(1, "comprar", "vaca 1")));
    EXPECT_EQ(game.get_animals().animals.size(), 1u);
    EXPECT_TRUE(sent_to_everyone(market.handle(1, "vender", "vaca 1")));
    EXPECT_TRUE(game.get_animals().animals.empty());
}
