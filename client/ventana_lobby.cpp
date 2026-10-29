#include "ventana_lobby.h"

#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>

#include "../common/byte_io.h"

#include "ui_ventana_lobby.h"

VentanaLobby::VentanaLobby(Lobby& lobby_, ModoLobby modo_, QWidget* parent):
        QDialog(parent), lobby(lobby_), modo(modo_) {
    Ui::VentanaLobby ventana;
    ventana.setupUi(this);

    const bool crear = (modo == ModoLobby::Crear);
    setWindowTitle(crear ? "Crear partida" : "Unirse a una partida");
    ventana.botonConfirmar->setText(crear ? "Crear partida" : "Unirse");

    ventana.etiquetaPartida->setVisible(crear);
    ventana.inputPartida->setVisible(crear);
    ventana.etiquetaCodigo->setVisible(!crear);
    ventana.inputCodigo->setVisible(!crear);
}

void VentanaLobby::on_botonConfirmar_clicked() {
    QLineEdit* inputPersonaje = findChild<QLineEdit*>("inputPersonaje");
    QLineEdit* inputPartida = findChild<QLineEdit*>("inputPartida");
    QLineEdit* inputCodigo = findChild<QLineEdit*>("inputCodigo");

    try {
        if (modo == ModoLobby::Crear) {
            procesar(lobby.crear_partida(inputPartida->text().toStdString(),
                                         inputPersonaje->text().toStdString()),
                     true);
        } else {
            procesar(lobby.unirse(inputCodigo->text().trimmed().toUpper().toStdString(),
                                  inputPersonaje->text().toStdString()),
                     false);
        }
    } catch (const ConnectionClosed&) {
        QMessageBox::critical(this, "Error", "Se perdió la conexión con el servidor.");
        reject();
    }
}
void VentanaLobby::on_botonVolver_clicked() { done(CODIGO_VOLVER); }

void VentanaLobby::procesar(const ResultadoLobby& r, bool mostrar_codigo) {
    if (!r.ok) {
        QLabel* etiqueta_error = findChild<QLabel*>("etiquetaError");
        etiqueta_error->setText(QString::fromStdString(r.error));
        return;
    }
    resultado = r;
    if (mostrar_codigo) {
        QMessageBox::information(
                this, "Partida creada",
                QString("Código de invitación: %1").arg(QString::fromStdString(r.codigo)));
    }
    accept();
}

ResultadoLobby mostrar_ventana_lobby(Lobby& lobby) {
    while (true) {
        MenuLobby menu;
        if (menu.exec() != QDialog::Accepted) {
            return ResultadoLobby{false, 0, "", ""};
        }

        VentanaLobby formulario(lobby, menu.get_modo());
        const int salida = formulario.exec();
        if (salida == VentanaLobby::CODIGO_VOLVER) {
            continue;
        }
        return formulario.get_resultado();  // ok == false
    }
}
