#include <QMessageBox>

#include "ventana_lobby.h"

VentanaLobby::VentanaLobby(Lobby& lobby, QWidget* parent):
        QDialog(parent), lobby(lobby), boton_crear("Crear partida"), boton_unirse("Unirse") {
    setWindowTitle("Lobby");

    etiqueta_error.setStyleSheet("color: red;");
    etiqueta_error.setWordWrap(true);

    formulario.addRow("Personaje:", &nombre_personaje);
    formulario.addRow("Nombre de la partida:", &nombre_partida);
    formulario.addRow("Código de invitación:", &codigo);
    formulario.addRow(&boton_crear);
    formulario.addRow(&boton_unirse);
    formulario.addRow(&etiqueta_error);
    setLayout(&formulario);

    connect(&boton_crear, &QPushButton::clicked, this, &VentanaLobby::on_crear);
    connect(&boton_unirse, &QPushButton::clicked, this, &VentanaLobby::on_unirse);
}

void VentanaLobby::on_crear() {
    try {
        procesar(lobby.crear_partida(nombre_partida.text().toStdString(),
                                     nombre_personaje.text().toStdString()),
                 true);
    } catch (const ConnectionClosed&) {
        QMessageBox::critical(this, "Error", "Se perdió la conexión con el servidor.");
        reject();
    }
}

void VentanaLobby::on_unirse() {
    try {
        procesar(lobby.unirse(codigo.text().trimmed().toUpper().toStdString(),
                              nombre_personaje.text().toStdString()),
                 false);
    } catch (const ConnectionClosed&) {
        QMessageBox::critical(this, "Error", "Se perdió la conexión con el servidor.");
        reject();
    }
}

void VentanaLobby::procesar(const ResultadoLobby& r, bool mostrar_codigo) {
    if (!r.ok) {
        etiqueta_error.setText(QString::fromStdString(r.error));  
        return;
    }
    resultado = r;
    if (mostrar_codigo) {
        QMessageBox::information(this, "Partida creada",
                         "Código de invitación: " + QString::fromStdString(r.codigo));
    }
    accept(); 
}

ResultadoLobby mostrar_ventana_lobby(Lobby& lobby) {
    VentanaLobby ventana(lobby);
    ventana.exec();
    return ventana.get_resultado(); 
}