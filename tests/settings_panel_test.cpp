#include "client/settings/settings_panel.h"

#include <gtest/gtest.h>

#include "client/settings/audio_settings.h"

namespace {

constexpr int ANCHO_VISTA = 640;
constexpr int ALTO_VISTA = 480;

// Centro de un rectángulo del panel, para "hacer clic" en un control.
int centro_x(const PanelRect& r) { return r.x + r.ancho / 2; }
int centro_y(const PanelRect& r) { return r.y + r.alto / 2; }

// Panel abierto, listo para recibir clics.
struct PanelAbierto {
    AudioSettings audio;
    SettingsPanel panel{ANCHO_VISTA, ALTO_VISTA, audio, "ABC123"};

    PanelAbierto() { panel.toggle(); }
};

}  // namespace

TEST(AudioSettings, VolumesAreClampedBetweenZeroAndMax) {
    AudioSettings audio;
    audio.set_music_volume(150);
    audio.set_sound_volume(-20);
    EXPECT_EQ(audio.get_music_volume(), AudioSettings::VOLUMEN_MAXIMO);
    EXPECT_EQ(audio.get_sound_volume(), 0);
}

// ESC abre el panel y otro ESC lo cierra.
TEST(SettingsPanel, ToggleOpensAndCloses) {
    AudioSettings audio;
    SettingsPanel panel(ANCHO_VISTA, ALTO_VISTA, audio, "ABC123");
    EXPECT_FALSE(panel.is_open());
    panel.toggle();
    EXPECT_TRUE(panel.is_open());
    panel.toggle();
    EXPECT_FALSE(panel.is_open());
}

// Con el panel cerrado, los clics no hacen nada.
TEST(SettingsPanel, ClosedPanelIgnoresClicks) {
    AudioSettings audio;
    SettingsPanel panel(ANCHO_VISTA, ALTO_VISTA, audio, "ABC123");
    const PanelRect& salir = panel.get_quit_button();
    EXPECT_EQ(panel.mouse_down(centro_x(salir), centro_y(salir)), PanelAction::NONE);
}

// El panel queda centrado en la vista.
TEST(SettingsPanel, IsCenteredInTheView) {
    PanelAbierto p;
    const PanelRect& caja = p.panel.get_panel();
    EXPECT_EQ(caja.x + caja.ancho / 2, ANCHO_VISTA / 2);
    EXPECT_EQ(caja.y + caja.alto / 2, ALTO_VISTA / 2);
}

// Un clic en un slider pone el volumen según dónde se tocó: el inicio es 0,
// la mitad es 50 y el final es el máximo.
TEST(SettingsPanel, ClickingASliderSetsTheVolume) {
    PanelAbierto p;
    const PanelRect& musica = p.panel.get_music_slider();

    EXPECT_EQ(p.panel.mouse_down(musica.x, centro_y(musica)), PanelAction::VOLUME_CHANGED);
    EXPECT_EQ(p.audio.get_music_volume(), 0);
    p.panel.mouse_up();

    p.panel.mouse_down(centro_x(musica), centro_y(musica));
    EXPECT_EQ(p.audio.get_music_volume(), 50);
    p.panel.mouse_up();

    p.panel.mouse_down(musica.x + musica.ancho - 1, centro_y(musica));
    EXPECT_EQ(p.audio.get_music_volume(), 99);
    p.panel.mouse_up();

    // El volumen del sonido no se tocó.
    EXPECT_EQ(p.audio.get_sound_volume(), AudioSettings::VOLUMEN_INICIAL);
}

// Arrastrando el slider cambia el volumen, aunque el mouse se salga del
// slider (se recorta a 0 o al máximo). Al soltar, deja de cambiar.
TEST(SettingsPanel, DraggingASliderChangesTheVolumeUntilRelease) {
    PanelAbierto p;
    const PanelRect& sonido = p.panel.get_sound_slider();

    p.panel.mouse_down(sonido.x, centro_y(sonido));
    EXPECT_EQ(p.panel.mouse_move(sonido.x + sonido.ancho + 100, 0), PanelAction::VOLUME_CHANGED);
    EXPECT_EQ(p.audio.get_sound_volume(), AudioSettings::VOLUMEN_MAXIMO);

    p.panel.mouse_up();
    EXPECT_EQ(p.panel.mouse_move(sonido.x, centro_y(sonido)), PanelAction::NONE);
    EXPECT_EQ(p.audio.get_sound_volume(), AudioSettings::VOLUMEN_MAXIMO);
}

// "Código Multiplayer" muestra el código y pide copiarlo al portapapeles.
TEST(SettingsPanel, CodeButtonShowsAndCopiesTheCode) {
    PanelAbierto p;
    EXPECT_FALSE(p.panel.is_code_visible());
    const PanelRect& codigo = p.panel.get_code_button();

    EXPECT_EQ(p.panel.mouse_down(centro_x(codigo), centro_y(codigo)), PanelAction::COPY_CODE);
    EXPECT_TRUE(p.panel.is_code_visible());
    EXPECT_EQ(p.panel.get_code(), "ABC123");
}

TEST(SettingsPanel, ResumeButtonClosesThePanel) {
    PanelAbierto p;
    const PanelRect& volver = p.panel.get_resume_button();
    EXPECT_EQ(p.panel.mouse_down(centro_x(volver), centro_y(volver)), PanelAction::NONE);
    EXPECT_FALSE(p.panel.is_open());
}

TEST(SettingsPanel, QuitButtonAsksToQuit) {
    PanelAbierto p;
    const PanelRect& salir = p.panel.get_quit_button();
    EXPECT_EQ(p.panel.mouse_down(centro_x(salir), centro_y(salir)), PanelAction::QUIT);
}

// Un clic en una parte del panel sin controles no hace nada.
TEST(SettingsPanel, ClickingOutsideTheControlsDoesNothing) {
    PanelAbierto p;
    EXPECT_EQ(p.panel.mouse_down(0, 0), PanelAction::NONE);
    EXPECT_TRUE(p.panel.is_open());
}

// El botón Controles cierra el panel y pide mostrar la pantalla de controles.
TEST(SettingsPanel, ControlsButtonShowsTheControls) {
    AudioSettings audio;
    SettingsPanel panel(640, 640, audio, "ABC123");
    panel.toggle();
    const PanelRect& controles = panel.get_controls_button();
    EXPECT_EQ(panel.mouse_down(controles.x + controles.ancho / 2, controles.y + controles.alto / 2),
              PanelAction::SHOW_CONTROLS);
    EXPECT_FALSE(panel.is_open());
}

// Los botones no se pisan entre sí y entran en el panel.
TEST(SettingsPanel, ButtonsDoNotOverlap) {
    AudioSettings audio;
    const SettingsPanel panel(640, 640, audio, "ABC123");
    const PanelRect* botones[] = {&panel.get_code_button(), &panel.get_controls_button(),
                                  &panel.get_resume_button(), &panel.get_quit_button()};
    for (size_t i = 0; i + 1 < 4; ++i) {
        EXPECT_LE(botones[i]->y + botones[i]->alto, botones[i + 1]->y);
    }
    const PanelRect& caja = panel.get_panel();
    EXPECT_LE(panel.get_quit_button().y + panel.get_quit_button().alto, caja.y + caja.alto);
}
