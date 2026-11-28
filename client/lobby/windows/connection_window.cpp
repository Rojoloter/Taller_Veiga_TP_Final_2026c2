#include "connection_window.h"

#include <exception>
#include <string>
#include <utility>

#include "../../../common/network/socket.h"

#include "ui_connection_window.h"

ConnectionWindow::ConnectionWindow(QWidget* parent):
        QDialog(parent), ui(std::make_unique<Ui::ConnectionWindow>()) {
    ui->setupUi(this);
}

ConnectionWindow::~ConnectionWindow() = default;

void ConnectionWindow::on_botonConectar_clicked() {
    const std::string host = ui->inputServidor->text().trimmed().toStdString();
    const std::string port = ui->inputPuerto->text().trimmed().toStdString();
    if (host.empty() || port.empty()) {
        ui->etiquetaError->setText("Completá el servidor y el puerto.");
        return;
    }

    try {
        protocol = std::make_unique<ClientProtocol>(Socket(host.c_str(), port.c_str()));
        accept();
    } catch (const std::exception& e) {
        // ResolverError (host desconocido) o LibError (rechazada, inalcanzable...).
        ui->etiquetaError->setText(QString("No se pudo conectar: %1").arg(e.what()));
    }
}

std::unique_ptr<ClientProtocol> ConnectionWindow::take_protocol() { return std::move(protocol); }
