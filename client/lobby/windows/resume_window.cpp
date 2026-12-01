#include "resume_window.h"

#include <QHeaderView>
#include <QIcon>
#include <QMessageBox>
#include <QStringList>
#include <QTableWidgetItem>
#include <exception>

#include "../../../common/network/byte_io.h"
#include "../../character/character_sprite.h"

#include "ui_resume_window.h"

namespace {

constexpr int ESCALA_ICONO = 2;
enum Columna { IMAGEN = 0, PARTIDA, PERSONAJE, MULTIJUGADOR, CANTIDAD_COLUMNAS };

}  // namespace

ResumeWindow::ResumeWindow(Lobby& lobby_, const std::vector<SavedGame>& partidas_, QWidget* parent):
        QDialog(parent),
        ui(std::make_unique<Ui::ResumeWindow>()),
        lobby(lobby_),
        partidas(partidas_) {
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
    const int fila = ui->tablaPartidas->currentRow();
    if (fila < 0 || fila >= static_cast<int>(partidas.size())) {
        ui->etiquetaError->setText("Elegí una partida para retomar.");
        return;
    }
    ui->etiquetaError->clear();
    const SavedGame& partida = partidas[static_cast<size_t>(fila)];
    try {
        const LobbyResult r = lobby.join_game(partida.codigo, partida.personaje);
        if (!r.ok) {
            // Por ejemplo, ese personaje ya está jugando, o el guardado no se pudo leer.
            ui->etiquetaError->setText(QString::fromStdString(r.error));
            return;
        }
        resultado = r;
        elegido = partida.personaje;
        accept();
    } catch (const ConnectionClosed&) {
        QMessageBox::critical(this, "Error", "Se perdió la conexión con el servidor.");
        done(CONNECTION_LOST);
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Error",
                              QString("Error de comunicación con el servidor: %1").arg(e.what()));
        done(CONNECTION_LOST);
    }
}

void ResumeWindow::on_botonVolver_clicked() { done(CODIGO_VOLVER); }
