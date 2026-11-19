#include "resume_window.h"

#include <QHeaderView>
#include <QIcon>
#include <QMessageBox>
#include <QStringList>
#include <QTableWidgetItem>

#include "../../character/character_sprite.h"

#include "ui_resume_window.h"

namespace {

constexpr int ESCALA_ICONO = 2;
enum Columna { IMAGEN = 0, PARTIDA, PERSONAJE, MULTIJUGADOR, CANTIDAD_COLUMNAS };

}  // namespace

ResumeWindow::ResumeWindow(const std::vector<SavedGame>& partidas, QWidget* parent):
        QDialog(parent), ui(std::make_unique<Ui::ResumeWindow>()) {
    ui->setupUi(this);
    show_games(partidas);
}

ResumeWindow::~ResumeWindow() = default;

void ResumeWindow::show_games(const std::vector<SavedGame>& partidas) {
    QTableWidget* tabla = ui->tablaPartidas;
    tabla->setColumnCount(CANTIDAD_COLUMNAS);
    tabla->setHorizontalHeaderLabels(QStringList{"", "Partida", "Personaje", "Multijugador"});
    tabla->verticalHeader()->setVisible(false);
    tabla->setIconSize(character_frame(Hairstyle::BALD, 0, ESCALA_ICONO).size());
    tabla->setRowCount(static_cast<int>(partidas.size()));

    for (int fila = 0; fila < static_cast<int>(partidas.size()); ++fila) {
        const SavedGame& partida = partidas[static_cast<size_t>(fila)];
        const QIcon imagen(character_frame(partida.personaje.peinado, 0, ESCALA_ICONO));
        tabla->setItem(fila, IMAGEN, new QTableWidgetItem(imagen, ""));
        tabla->setItem(fila, PARTIDA,
                       new QTableWidgetItem(QString::fromStdString(partida.nombre_partida)));
        tabla->setItem(fila, PERSONAJE,
                       new QTableWidgetItem(QString::fromStdString(partida.personaje.nombre)));
        tabla->setItem(fila, MULTIJUGADOR,
                       new QTableWidgetItem(partida.multijugador ? "Sí" : "No"));
    }

    tabla->resizeRowsToContents();
    tabla->resizeColumnToContents(IMAGEN);
    tabla->horizontalHeader()->setSectionResizeMode(PARTIDA, QHeaderView::Stretch);
    tabla->horizontalHeader()->setSectionResizeMode(PERSONAJE, QHeaderView::ResizeToContents);
    tabla->horizontalHeader()->setSectionResizeMode(MULTIJUGADOR, QHeaderView::ResizeToContents);

    if (partidas.empty()) {
        ui->etiquetaError->setText("No hay partidas guardadas.");
        ui->botonRetomar->setEnabled(false);
    }
}

void ResumeWindow::on_botonRetomar_clicked() {
    if (ui->tablaPartidas->currentRow() < 0) {
        ui->etiquetaError->setText("Elegí una partida para retomar.");
        return;
    }
    ui->etiquetaError->clear();
    // TODO: pedirle al server que cargue la partida cuando exista la persistencia.
    QMessageBox::information(this, "Retomar partida",
                             "Todavía no se pueden retomar partidas: falta implementar el "
                             "guardado de partidas en el servidor.");
}

void ResumeWindow::on_botonVolver_clicked() { reject(); }
