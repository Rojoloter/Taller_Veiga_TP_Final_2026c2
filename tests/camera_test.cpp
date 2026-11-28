#include "client/render/camera.h"

#include <gtest/gtest.h>

#include "common/messages/types.h"

namespace {

// Vista de 640x480 con baldosas de 32 px: entran 20x15 baldosas.
constexpr int ANCHO_VISTA = 640;
constexpr int ALTO_VISTA = 480;
constexpr int TAM_BALDOSA = 32;

Camera nueva_camara() { return Camera(ANCHO_VISTA, ALTO_VISTA, TAM_BALDOSA); }

}  // namespace

// En el medio de una zona grande, el jugador queda en el centro de la vista.
TEST(Camera, CentersThePlayerInABigZone) {
    Camera camara = nueva_camara();
    camara.follow(Position{50, 40}, 100, 100);

    const ScreenPoint jugador = camara.to_screen(50, 40);
    EXPECT_EQ(jugador.x + TAM_BALDOSA / 2, ANCHO_VISTA / 2);
    EXPECT_EQ(jugador.y + TAM_BALDOSA / 2, ALTO_VISTA / 2);
}

// Cerca de la esquina superior izquierda la vista se frena en el borde: la
// baldosa (0, 0) queda pegada a la esquina de la pantalla.
TEST(Camera, StopsAtTheTopLeftEdge) {
    Camera camara = nueva_camara();
    camara.follow(Position{1, 1}, 100, 100);

    const ScreenPoint origen = camara.to_screen(0, 0);
    EXPECT_EQ(origen.x, 0);
    EXPECT_EQ(origen.y, 0);
}

// Cerca de la esquina inferior derecha también se frena: la última baldosa
// queda pegada al borde de la pantalla.
TEST(Camera, StopsAtTheBottomRightEdge) {
    Camera camara = nueva_camara();
    camara.follow(Position{99, 99}, 100, 100);

    const ScreenPoint ultima = camara.to_screen(99, 99);
    EXPECT_EQ(ultima.x + TAM_BALDOSA, ANCHO_VISTA);
    EXPECT_EQ(ultima.y + TAM_BALDOSA, ALTO_VISTA);
}

// Una zona más chica que la vista se centra en la pantalla, esté donde esté
// el jugador.
TEST(Camera, CentersAZoneSmallerThanTheView) {
    Camera camara = nueva_camara();
    camara.follow(Position{0, 0}, 10, 5);  // 320x160 px

    const ScreenPoint origen = camara.to_screen(0, 0);
    EXPECT_EQ(origen.x, (ANCHO_VISTA - 10 * TAM_BALDOSA) / 2);
    EXPECT_EQ(origen.y, (ALTO_VISTA - 5 * TAM_BALDOSA) / 2);
}

// Solo se dibujan las baldosas que entran en la vista.
TEST(Camera, VisibleTilesAreOnlyTheOnesOnScreen) {
    Camera camara = nueva_camara();
    camara.follow(Position{1, 1}, 100, 100);

    const TileRange visibles = camara.visible_tiles(100, 100);
    EXPECT_EQ(visibles.primera_x, 0);
    EXPECT_EQ(visibles.primera_y, 0);
    EXPECT_EQ(visibles.ultima_x, ANCHO_VISTA / TAM_BALDOSA - 1);
    EXPECT_EQ(visibles.ultima_y, ALTO_VISTA / TAM_BALDOSA - 1);
}

// Con la zona centrada (más chica que la vista), las baldosas visibles son
// todas las de la zona, sin salirse de sus límites.
TEST(Camera, VisibleTilesNeverLeaveTheZone) {
    Camera camara = nueva_camara();
    camara.follow(Position{0, 0}, 10, 5);

    const TileRange visibles = camara.visible_tiles(10, 5);
    EXPECT_EQ(visibles.primera_x, 0);
    EXPECT_EQ(visibles.primera_y, 0);
    EXPECT_EQ(visibles.ultima_x, 9);
    EXPECT_EQ(visibles.ultima_y, 4);
}

// A mitad de camino entre dos baldosas, el jugador sigue centrado: la cámara
// se mueve de a píxeles, no de a baldosas.
TEST(Camera, FollowsAPointBetweenTwoTiles) {
    Camera camara = nueva_camara();
    const int mundo_x = 50 * TAM_BALDOSA + TAM_BALDOSA / 2;  // entre la 50 y la 51
    const int mundo_y = 40 * TAM_BALDOSA;
    camara.follow_point(mundo_x, mundo_y, 100, 100);

    const ScreenPoint jugador = camara.world_to_screen(mundo_x, mundo_y);
    EXPECT_EQ(jugador.x + TAM_BALDOSA / 2, ANCHO_VISTA / 2);
    EXPECT_EQ(jugador.y + TAM_BALDOSA / 2, ALTO_VISTA / 2);
}

// Seguir una baldosa con follow o su esquina con follow_point es lo mismo.
TEST(Camera, FollowAndFollowPointAgreeOnWholeTiles) {
    Camera por_baldosa = nueva_camara();
    Camera por_pixel = nueva_camara();
    por_baldosa.follow(Position{30, 20}, 100, 100);
    por_pixel.follow_point(30 * TAM_BALDOSA, 20 * TAM_BALDOSA, 100, 100);

    EXPECT_EQ(por_baldosa.to_screen(0, 0).x, por_pixel.to_screen(0, 0).x);
    EXPECT_EQ(por_baldosa.to_screen(0, 0).y, por_pixel.to_screen(0, 0).y);
}

// Un píxel de la pantalla cae en la baldosa que se dibuja ahí.
TEST(Camera, ToTileIsTheInverseOfToScreen) {
    Camera camara = nueva_camara();
    camara.follow(Position{50, 40}, 100, 100);

    const ScreenPoint esquina = camara.to_screen(52, 41);
    const Position adentro = camara.to_tile(esquina.x + TAM_BALDOSA - 1, esquina.y + 5);
    EXPECT_EQ(adentro.x, 52);
    EXPECT_EQ(adentro.y, 41);
}

// En el margen de una zona centrada (más chica que la vista), el píxel cae
// fuera de la zona: la baldosa -1, no la 0.
TEST(Camera, ToTileLeftOfTheZoneIsNegative) {
    Camera camara = nueva_camara();
    camara.follow(Position{0, 0}, 10, 5);

    const ScreenPoint origen = camara.to_screen(0, 0);
    const Position afuera = camara.to_tile(origen.x - 1, origen.y - 1);
    EXPECT_EQ(afuera.x, -1);
    EXPECT_EQ(afuera.y, -1);
}
