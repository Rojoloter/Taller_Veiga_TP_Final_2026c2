#ifndef CONNECTION_WINDOW_H
#define CONNECTION_WINDOW_H

#include <QDialog>
#include <memory>

#include "../../network/client_protocol.h"

namespace Ui {
class ConnectionWindow;
}

// Primera pantalla del cliente: el usuario elige el servidor (host y puerto)
// y se conecta. Si la conexión falla, se muestra el error y puede reintentar.
class ConnectionWindow: public QDialog {
    Q_OBJECT

    std::unique_ptr<Ui::ConnectionWindow> ui;
    std::unique_ptr<ClientProtocol> protocol;

private slots:
    void on_botonConectar_clicked();

public:
    explicit ConnectionWindow(QWidget* parent = nullptr);
    ~ConnectionWindow() override;

    // El protocolo conectado al servidor elegido, o nullptr si el usuario
    // cerró la ventana sin conectarse.
    std::unique_ptr<ClientProtocol> take_protocol();
};

#endif
