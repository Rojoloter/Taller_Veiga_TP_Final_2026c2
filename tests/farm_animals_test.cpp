#include <set>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "common/messages/types.h"
#include "server/game_logic/farm/farm.h"
#include "server/server_error.h"

namespace {

// El interior de la cabaña (no importa para los animales, pero la Farm lo pide).
constexpr int ANCHO_CABANA = 5;
constexpr int ALTO_CABANA = 6;

std::vector<Position> pastoreo_de(std::vector<std::pair<int16_t, int16_t>> baldosas) {
    std::vector<Position> resultado;
    for (const auto& [x, y]: baldosas) {
        resultado.push_back({x, y});
    }
    return resultado;
}

}  // namespace

// Cada animal va a una baldosa distinta del pastoreo, en orden.
TEST(FarmAnimals, AnimalsGoToTheFirstFreeTiles) {
    Farm granja(10, 10, ANCHO_CABANA, ALTO_CABANA);
    granja.set_pasture(pastoreo_de({{4, 4}, {5, 4}, {6, 4}}));
    granja.add_cow();
    granja.add_chicken();

    EXPECT_EQ(granja.get_cows()[0].get_position().x, 4);
    EXPECT_EQ(granja.get_chickens()[0].get_position().x, 5);
}

// Los ids no se reusan: al vender un animal, el siguiente que llega tiene otro.
TEST(FarmAnimals, IdsAreStable) {
    Farm granja(10, 10, ANCHO_CABANA, ALTO_CABANA);
    granja.add_cow();
    granja.add_chicken();
    granja.add_cow();
    const uint16_t id_segunda_vaca = granja.get_cows()[1].get_id();
    granja.remove_cow(0);
    granja.add_chicken();

    EXPECT_EQ(granja.get_cows()[0].get_id(), id_segunda_vaca);  // No cambió.
    std::set<uint16_t> ids;
    for (const Cow& vaca: granja.get_cows()) ids.insert(vaca.get_id());
    for (const Chicken& gallina: granja.get_chickens()) ids.insert(gallina.get_id());
    EXPECT_EQ(ids.size(), 3u);
    EXPECT_EQ(ids.count(0), 0u);  // La vaca vendida no le cedió su id a nadie.
}

// Un animal no aparece sobre tierra arada.
TEST(FarmAnimals, AnimalsAvoidTilledSoil) {
    Farm granja(10, 10, ANCHO_CABANA, ALTO_CABANA);
    granja.set_pasture(pastoreo_de({{4, 4}, {5, 4}}));
    granja.treat_soil_block(4, 4);
    granja.add_chicken();
    EXPECT_EQ(granja.get_chickens()[0].get_position().x, 5);
}

// Si el pastoreo está lleno no entra otro animal, aunque no se llegó al máximo.
TEST(FarmAnimals, FullPastureRejectsAnimals) {
    Farm granja(10, 10, ANCHO_CABANA, ALTO_CABANA);
    granja.set_pasture(pastoreo_de({{4, 4}}));
    granja.add_cow();
    EXPECT_FALSE(granja.can_add_cow());
    EXPECT_FALSE(granja.can_add_chicken());
    EXPECT_THROW(granja.add_chicken(), MaxAnimalsError);
}

TEST(FarmAnimals, FindsAnimalsByTheirTile) {
    Farm granja(10, 10, ANCHO_CABANA, ALTO_CABANA);
    granja.set_pasture(pastoreo_de({{4, 4}, {5, 4}}));
    granja.add_cow();
    granja.add_chicken();

    EXPECT_EQ(granja.find_cow_at({4, 4}), 0);
    EXPECT_EQ(granja.find_chicken_at({5, 4}), 0);
    EXPECT_EQ(granja.find_cow_at({5, 4}), std::nullopt);
    EXPECT_TRUE(granja.has_animal_at({4, 4}));
    EXPECT_FALSE(granja.has_animal_at({6, 4}));
}
