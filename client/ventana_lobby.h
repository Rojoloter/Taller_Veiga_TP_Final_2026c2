#ifndef VENTANA_LOBBY_H
#define VENTANA_LOBBY_H

#include <QDialog>

#include "lobby.h"
#include "menu_lobby.h"

class VentanaLobby: public QDialog {
    Q_OBJECT

public:
    static constexpr int CODIGO_VOLVER = 2;

private:
    Lobby& lobby;
    ModoLobby modo;
    ResultadoLobby resultado{false, 0, "", ""};

    void procesar(const ResultadoLobby& r, bool mostrar_codigo);

private slots:
    void on_botonConfirmar_clicked();
    void on_botonVolver_clicked();

public:
    VentanaLobby(Lobby& lobby_, ModoLobby modo_, QWidget* parent = nullptr);

    const ResultadoLobby& get_resultado() const { return resultado; }
};

ResultadoLobby mostrar_ventana_lobby(Lobby& lobby);

#endif
