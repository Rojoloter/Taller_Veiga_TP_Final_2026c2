#ifndef MENU_LOBBY_H
#define MENU_LOBBY_H

#include <QDialog>

enum class ModoLobby { Crear, Unirse };


class MenuLobby: public QDialog {
    Q_OBJECT

    ModoLobby modo = ModoLobby::Crear;

private slots:
    void on_botonCrear_clicked();
    void on_botonUnirse_clicked();

public:
    explicit MenuLobby(QWidget* parent = nullptr);

    ModoLobby get_modo() const { return modo; }
};

#endif