#ifndef VENTANA_LOBBY_H
#define VENTANA_LOBBY_H

#include <QDialog>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

#include "../common/message.h"

#include "lobby.h"

class VentanaLobby: public QDialog {
    Q_OBJECT

    Lobby& lobby;
    ResultadoLobby resultado{false, 0, "", ""};
    QLineEdit nombre_personaje;
    QLineEdit nombre_partida;
    QLineEdit codigo;
    QPushButton boton_crear;
    QPushButton boton_unirse;
    QLabel etiqueta_error;
    QFormLayout formulario;

    void procesar(const ResultadoLobby& r, bool mostrar_codigo);

private slots:
    void on_crear();
    void on_unirse();

public:
    explicit VentanaLobby(Lobby& lobby, QWidget* parent = nullptr);

    const ResultadoLobby& get_resultado() const { return resultado; }
};

ResultadoLobby mostrar_ventana_lobby(Lobby& lobby);

#endif