#include "client/hud/selected_item_label.h"

#include <gtest/gtest.h>

#include "common/messages/types.h"

namespace {

const InventorySlot PICO{ItemType::PICKAXE, 1, ItemQuality::NONE};
const InventorySlot CARBON{ItemType::COAL, 5, ItemQuality::NONE};
const InventorySlot PAPAS{ItemType::POTATO, 3, ItemQuality::EXCELLENT};
const InventorySlot VACIO{};

}  // namespace

// Al elegir otro casillero aparece su nombre, con la cantidad.
TEST(SelectedItemLabel, ShowsTheNameWhenSelecting) {
    SelectedItemLabel nombre;
    nombre.update(0, PICO, 0);
    nombre.update(3, CARBON, 5000);
    EXPECT_EQ(nombre.text(5000), "Carbón x5");
}

// Dura un segundo.
TEST(SelectedItemLabel, DisappearsAfterOneSecond) {
    SelectedItemLabel nombre;
    nombre.update(3, CARBON, 1000);
    EXPECT_EQ(nombre.text(1000 + SelectedItemLabel::DURACION_MS - 1), "Carbón x5");
    nombre.update(3, CARBON, 1000 + SelectedItemLabel::DURACION_MS);  // Sigue elegido.
    EXPECT_EQ(nombre.text(1000 + SelectedItemLabel::DURACION_MS), "");
}

// Los cultivos dicen su calidad.
TEST(SelectedItemLabel, CropsSayTheirQuality) {
    SelectedItemLabel nombre;
    nombre.update(5, PAPAS, 0);
    EXPECT_EQ(nombre.text(0), "Papa (excelente) x3");
}

// Si en el casillero elegido aparece otro objeto (levanté un mineral), también se muestra.
TEST(SelectedItemLabel, ShowsWhenTheSelectedSlotGetsAnItem) {
    SelectedItemLabel nombre;
    nombre.update(4, VACIO, 0);
    EXPECT_EQ(nombre.text(0), "");
    nombre.update(4, CARBON, 3000);
    EXPECT_EQ(nombre.text(3000), "Carbón x5");
}

// Un casillero vacío no muestra nada.
TEST(SelectedItemLabel, EmptySlotShowsNothing) {
    SelectedItemLabel nombre;
    nombre.update(3, CARBON, 0);
    nombre.update(7, VACIO, 100);
    EXPECT_EQ(nombre.text(100), "");
}
