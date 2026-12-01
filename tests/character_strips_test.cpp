#include "client/character/character_strips.h"

#include <string>

#include <gtest/gtest.h>

#include "common/messages/types.h"
#include "common/resources_path.h"

// Todos los strips de todas las animaciones están en los assets, para todos
// los peinados (si faltara uno, el juego no arrancaría).
TEST(CharacterStrips, EveryStripIsInTheAssets) {
    for (const CharacterAnimation animacion: ALL_CHARACTER_ANIMATIONS) {
        EXPECT_NO_THROW(resource(character_body_strip(animacion))) << static_cast<int>(animacion);
        for (const Hairstyle peinado: ALL_HAIRSTYLES) {
            const std::string pelo = character_hair_strip(peinado, animacion);
            if (!pelo.empty()) {
                EXPECT_NO_THROW(resource(pelo)) << pelo;
            }
        }
        const std::string herramienta = character_tool_strip(animacion);
        if (!herramienta.empty()) {
            EXPECT_NO_THROW(resource(herramienta)) << herramienta;
        }
    }
}

// Quieto y corriendo no llevan herramienta; las acciones sí.
TEST(CharacterStrips, OnlyActionsHaveATool) {
    EXPECT_EQ(character_tool_strip(CharacterAnimation::IDLE), "");
    EXPECT_EQ(character_tool_strip(CharacterAnimation::RUN), "");
    EXPECT_NE(character_tool_strip(CharacterAnimation::DIG), "");
}

// Los pies quedan en el mismo punto del frame en todas las animaciones: si no,
// el personaje saltaría al pasar de caminar a usar una herramienta.
TEST(CharacterStrips, FeetStayInTheSamePlace) {
    const CharacterArea quieto = character_area(CharacterAnimation::IDLE);
    for (const CharacterAnimation animacion: ALL_CHARACTER_ANIMATIONS) {
        const CharacterArea area = character_area(animacion);
        EXPECT_EQ(area.x + area.pies_x, quieto.x + quieto.pies_x) << static_cast<int>(animacion);
        EXPECT_EQ(area.y + area.pies_y, quieto.y + quieto.pies_y) << static_cast<int>(animacion);
        // El recorte no se sale del frame.
        EXPECT_LE(area.x + area.ancho, CHARACTER_FRAME_WIDTH);
    }
}

TEST(CharacterStrips, EachToolHasItsAction) {
    EXPECT_EQ(tool_animation(ItemType::SHOVEL), CharacterAnimation::DIG);
    EXPECT_EQ(tool_animation(ItemType::WATERING_CAN), CharacterAnimation::WATERING);
    EXPECT_EQ(tool_animation(ItemType::PICKAXE), CharacterAnimation::MINING);
    EXPECT_EQ(tool_animation(ItemType::SWORD), CharacterAnimation::ATTACK);
    // Plantar no tiene animación de herramienta.
    EXPECT_EQ(tool_animation(ItemType::GREEN_ONION_SEED), std::nullopt);
    EXPECT_EQ(tool_animation(ItemType::NONE), std::nullopt);
}

// Las acciones son cortas: no dejan al jugador quieto mucho tiempo.
TEST(CharacterStrips, ActionsAreShort) {
    for (const CharacterAnimation animacion:
         {CharacterAnimation::DIG, CharacterAnimation::WATERING, CharacterAnimation::MINING,
          CharacterAnimation::ATTACK}) {
        EXPECT_GT(character_action_duration_ms(animacion), 0);
        EXPECT_LE(character_action_duration_ms(animacion), 800);
    }
}
