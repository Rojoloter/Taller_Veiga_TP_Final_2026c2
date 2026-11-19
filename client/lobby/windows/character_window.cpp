#include "character_window.h"

#include <algorithm>
#include <iterator>
#include <string>

#include "../../character/character_sprite.h"

#include "ui_character_window.h"

namespace {

constexpr int ESCALA_VISTA_PREVIA = 7;
constexpr int MILISEGUNDOS_POR_FRAME = 120;

}  // namespace

CharacterWindow::CharacterWindow(QWidget* parent):
        QDialog(parent),
        ui(std::make_unique<Ui::CharacterWindow>()),
        peinado_actual(static_cast<size_t>(std::distance(
                ALL_HAIRSTYLES.begin(),
                std::find(ALL_HAIRSTYLES.begin(), ALL_HAIRSTYLES.end(), Hairstyle::SHORT)))) {
    ui->setupUi(this);

    connect(&animacion, &QTimer::timeout, this, &CharacterWindow::advance_frame);
    animacion.start(MILISEGUNDOS_POR_FRAME);
    update_preview();
}

CharacterWindow::~CharacterWindow() = default;

void CharacterWindow::update_preview() {
    const Hairstyle peinado = ALL_HAIRSTYLES[peinado_actual];
    ui->vistaPrevia->setPixmap(character_frame(peinado, frame_actual, ESCALA_VISTA_PREVIA));
    ui->etiquetaPeinado->setText(QString("Peinado: %1").arg(hairstyle_name(peinado)));
}

void CharacterWindow::change_hairstyle(int paso) {
    const int cantidad = static_cast<int>(ALL_HAIRSTYLES.size());
    peinado_actual =
            static_cast<size_t>((static_cast<int>(peinado_actual) + paso + cantidad) % cantidad);
    update_preview();
}

void CharacterWindow::advance_frame() {
    frame_actual = (frame_actual + 1) % CHARACTER_IDLE_FRAMES;
    update_preview();
}

void CharacterWindow::on_botonPeinadoAnterior_clicked() { change_hairstyle(-1); }

void CharacterWindow::on_botonPeinadoSiguiente_clicked() { change_hairstyle(1); }

void CharacterWindow::on_botonContinuar_clicked() {
    const std::string nombre = ui->inputNombre->text().trimmed().toStdString();
    if (nombre.empty()) {
        ui->etiquetaError->setText("Elegí un nombre para tu personaje.");
        return;
    }
    personaje = Character{nombre, ALL_HAIRSTYLES[peinado_actual]};
    accept();
}

void CharacterWindow::on_botonVolver_clicked() { done(CODIGO_VOLVER); }
