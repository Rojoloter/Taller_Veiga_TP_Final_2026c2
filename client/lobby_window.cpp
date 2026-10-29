#include "lobby_window.h"

#include <QMessageBox>
#include <exception>
#include <string>

#include "../common/byte_io.h"

#include "ui_lobby_window.h"

LobbyWindow::LobbyWindow(Lobby& lobby_, LobbyMode modo_, QWidget* parent):
        QDialog(parent), ui(std::make_unique<Ui::LobbyWindow>()), lobby(lobby_), modo(modo_) {
    ui->setupUi(this);

    const bool crear = (modo == LobbyMode::CREATE);
    setWindowTitle(crear ? "Crear partida" : "Unirse a una partida");
    ui->botonConfirmar->setText(crear ? "Crear partida" : "Unirse");

    ui->etiquetaPartida->setVisible(crear);
    ui->inputPartida->setVisible(crear);
    ui->etiquetaCodigo->setVisible(!crear);
    ui->inputCodigo->setVisible(!crear);
}

LobbyWindow::~LobbyWindow() = default;

void LobbyWindow::on_botonConfirmar_clicked() {
    const std::string nombre_personaje = ui->inputPersonaje->text().trimmed().toStdString();
    try {
        if (modo == LobbyMode::CREATE) {
            handle_result(lobby.create_game(ui->inputPartida->text().trimmed().toStdString(),
                                            nombre_personaje));
        } else {
            handle_result(lobby.join_game(ui->inputCodigo->text().trimmed().toUpper().toStdString(),
                                          nombre_personaje));
        }
    } catch (const ConnectionClosed&) {
        QMessageBox::critical(this, "Error", "Se perdió la conexión con el servidor.");
        done(CONNECTION_LOST);
    } catch (const std::exception& e) {
        // El server respondió algo inesperado: ya no se puede confiar en el
        // protocolo, así que también se descarta la conexión.
        QMessageBox::critical(this, "Error",
                              QString("Error de comunicación con el servidor: %1").arg(e.what()));
        done(CONNECTION_LOST);
    }
}

void LobbyWindow::on_botonVolver_clicked() { done(CODIGO_VOLVER); }

void LobbyWindow::handle_result(const LobbyResult& r) {
    if (!r.ok) {
        ui->etiquetaError->setText(QString::fromStdString(r.error));
        return;
    }
    resultado = r;
    if (modo == LobbyMode::CREATE) {
        QMessageBox::information(
                this, "Partida creada",
                QString("Código de invitación: %1").arg(QString::fromStdString(r.codigo)));
    }
    accept();
}

LobbyOutcome run_lobby(Lobby& lobby, LobbyResult& resultado) {
    while (true) {
        LobbyMenu menu;
        if (menu.exec() != QDialog::Accepted) {
            return LobbyOutcome::CANCELLED;
        }

        LobbyWindow formulario(lobby, menu.get_mode());
        switch (formulario.exec()) {
            case LobbyWindow::CODIGO_VOLVER:
                continue;
            case LobbyWindow::CONNECTION_LOST:
                return LobbyOutcome::CONNECTION_LOST;
            case QDialog::Accepted:
                resultado = formulario.get_result();
                return LobbyOutcome::JOINED;
            default:
                return LobbyOutcome::CANCELLED;
        }
    }
}
