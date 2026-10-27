#include "menu_lobby.h"

#include "ui_menu_lobby.h"

MenuLobby::MenuLobby(QWidget* parent): QDialog(parent) {
    Ui::MenuLobby menu;
    menu.setupUi(this);
}

void MenuLobby::on_botonCrear_clicked() {
    modo = ModoLobby::Crear;
    accept();
}

void MenuLobby::on_botonUnirse_clicked() {
    modo = ModoLobby::Unirse;
    accept();
}