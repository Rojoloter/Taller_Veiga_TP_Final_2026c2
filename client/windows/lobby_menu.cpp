#include "lobby_menu.h"

#include "ui_lobby_menu.h"

LobbyMenu::LobbyMenu(QWidget* parent): QDialog(parent), ui(std::make_unique<Ui::LobbyMenu>()) {
    ui->setupUi(this);
}

LobbyMenu::~LobbyMenu() = default;

void LobbyMenu::on_botonCrear_clicked() {
    modo = LobbyMode::CREATE;
    accept();
}

void LobbyMenu::on_botonUnirse_clicked() {
    modo = LobbyMode::JOIN;
    accept();
}

void LobbyMenu::on_botonRetomar_clicked() {
    modo = LobbyMode::RESUME;
    accept();
}
