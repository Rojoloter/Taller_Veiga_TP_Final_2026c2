#ifndef LOBBY_MENU_H
#define LOBBY_MENU_H

#include <QDialog>
#include <memory>

namespace Ui {
class LobbyMenu;
}

enum class LobbyMode { CREATE, JOIN, RESUME };

// Primera pantalla del lobby: elegir entre crear una partida, unirse a una o
// retomar una partida guardada.
class LobbyMenu: public QDialog {
    Q_OBJECT

    std::unique_ptr<Ui::LobbyMenu> ui;
    LobbyMode modo = LobbyMode::CREATE;

private slots:
    void on_botonCrear_clicked();
    void on_botonUnirse_clicked();
    void on_botonRetomar_clicked();

public:
    explicit LobbyMenu(QWidget* parent = nullptr);
    ~LobbyMenu() override;

    LobbyMode get_mode() const { return modo; }
};

#endif
