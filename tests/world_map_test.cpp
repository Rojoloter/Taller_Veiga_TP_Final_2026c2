#include "client/hud/map/world_map.h"

#include <algorithm>
#include <iterator>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "common/map/map.h"

namespace {

const PanelRect DISPONIBLE{0, 0, 600, 400};

Zone granja_de_prueba() {
    Zone granja(ZoneKind::FARM, 40, 30);
    granja.add_object({ObjectType::CABIN, 10, 5});  // 5x6
    granja.add_object({ObjectType::TREE, 2, 2});    // No es un punto de interés.
    return granja;
}

Zone pueblo_de_prueba() {
    Zone pueblo(ZoneKind::TOWN, 75, 50);
    pueblo.add_object({ObjectType::MARKET, 20, 10});
    pueblo.add_object({ObjectType::COMMUNITY_CENTER, 40, 20});
    pueblo.add_object({ObjectType::MINE_ENTRANCE, 74, 15});
    return pueblo;
}

bool inside(const PanelRect& adentro, const PanelRect& afuera) {
    return adentro.x >= afuera.x && adentro.y >= afuera.y &&
           adentro.x + adentro.ancho <= afuera.x + afuera.ancho &&
           adentro.y + adentro.alto <= afuera.y + afuera.alto;
}

bool overlap(const PanelRect& a, const PanelRect& b) {
    return a.x < b.x + b.ancho && b.x < a.x + a.ancho && a.y < b.y + b.alto && b.y < a.y + a.alto;
}

}  // namespace

TEST(WorldMap, OpensAndClosesWithM) {
    WorldMap mapa;
    EXPECT_FALSE(mapa.is_open());
    mapa.toggle();
    EXPECT_TRUE(mapa.is_open());
    mapa.toggle();
    EXPECT_FALSE(mapa.is_open());
    mapa.toggle();
    mapa.close();
    EXPECT_FALSE(mapa.is_open());
}

// Las dos zonas entran sin pisarse, y con la misma escala (así se ve cuál es
// más grande).
TEST(WorldMap, BothZonesFitWithTheSameScale) {
    const WorldMapLayout lugares =
            layout_world_map(DISPONIBLE, granja_de_prueba(), pueblo_de_prueba(), 20);

    EXPECT_TRUE(inside(lugares.granja.area, DISPONIBLE));
    EXPECT_TRUE(inside(lugares.pueblo.area, DISPONIBLE));
    EXPECT_FALSE(overlap(lugares.granja.area, lugares.pueblo.area));
    EXPECT_EQ(lugares.granja.tam_baldosa, lugares.pueblo.tam_baldosa);
    EXPECT_GE(lugares.granja.tam_baldosa, 1);
    EXPECT_EQ(lugares.pueblo.area.ancho, 75 * lugares.pueblo.tam_baldosa);
}

// En un espacio cuadrado conviene apilarlas (las baldosas quedan más grandes);
// en uno muy ancho, una al lado de la otra.
TEST(WorldMap, PicksTheArrangementWithBiggerTiles) {
    const WorldMapLayout cuadrado =
            layout_world_map({0, 0, 560, 500}, granja_de_prueba(), pueblo_de_prueba(), 20);
    EXPECT_LT(cuadrado.granja.area.y, cuadrado.pueblo.area.y);  // Granja arriba.
    // Una al lado de la otra entrarían con baldosas de (560 - 20) / (40 + 75) = 4 px.
    EXPECT_GT(cuadrado.granja.tam_baldosa, 4);

    const WorldMapLayout ancho =
            layout_world_map({0, 0, 1200, 300}, granja_de_prueba(), pueblo_de_prueba(), 20);
    EXPECT_LT(ancho.granja.area.x, ancho.pueblo.area.x);  // Granja a la izquierda.
    EXPECT_FALSE(overlap(ancho.granja.area, ancho.pueblo.area));
}

// Cualquier tamaño de mundo entra (el mapa no depende de un mundo en particular).
TEST(WorldMap, AnyWorldSizeFits) {
    const Zone chica(ZoneKind::FARM, 5, 5);
    const Zone enorme(ZoneKind::TOWN, 300, 200);
    const WorldMapLayout lugares = layout_world_map(DISPONIBLE, chica, enorme, 20);
    EXPECT_TRUE(inside(lugares.granja.area, DISPONIBLE));
    EXPECT_TRUE(inside(lugares.pueblo.area, DISPONIBLE));
}

TEST(WorldMap, SingleZoneIsCentered) {
    const ZoneLayout lugar = layout_single_zone(DISPONIBLE, granja_de_prueba());
    EXPECT_TRUE(inside(lugar.area, DISPONIBLE));
    EXPECT_EQ(lugar.area.x + lugar.area.ancho / 2, DISPONIBLE.ancho / 2);
}

TEST(WorldMap, ScreenPositionOfATile) {
    const ZoneLayout lugar{{100, 50, 400, 300}, 4};
    EXPECT_EQ(lugar.screen_x(0), 100);
    EXPECT_EQ(lugar.screen_x(10), 140);
    EXPECT_EQ(lugar.screen_y(3), 62);
}

// Los puntos de interés salen del tipo de cada objeto, no de su posición.
TEST(WorldMap, PointsOfInterestComeFromTheObjects) {
    const std::vector<PointOfInterest> granja = points_of_interest(granja_de_prueba());
    ASSERT_EQ(granja.size(), 1u);
    EXPECT_EQ(granja[0].nombre, "Casa");
    EXPECT_EQ(granja[0].baldosa_x, 10 + 5 / 2);  // Centro de la cabaña.
    EXPECT_EQ(granja[0].baldosa_y, 5 + 6 / 2);

    const std::vector<PointOfInterest> pueblo = points_of_interest(pueblo_de_prueba());
    std::vector<std::string> nombres;
    std::transform(pueblo.begin(), pueblo.end(), std::back_inserter(nombres),
                   [](const PointOfInterest& punto) { return punto.nombre; });
    EXPECT_EQ(nombres, (std::vector<std::string>{"Mercado", "Centro comunitario", "Mina"}));
}

TEST(WorldMap, MineEntrance) {
    const auto entrada = mine_entrance(pueblo_de_prueba());
    ASSERT_TRUE(entrada.has_value());
    EXPECT_EQ(entrada->baldosa_x, 74);
    EXPECT_FALSE(mine_entrance(granja_de_prueba()).has_value());
}

// Los jugadores dentro de la cabaña se marcan sobre la casa, en la granja.
TEST(WorldMap, CabinLocation) {
    const auto casa = cabin_location(granja_de_prueba());
    ASSERT_TRUE(casa.has_value());
    EXPECT_EQ(casa->baldosa_x, 12);  // Centro de la cabaña de 5x6 en (10, 5).
    EXPECT_FALSE(cabin_location(pueblo_de_prueba()).has_value());
}
