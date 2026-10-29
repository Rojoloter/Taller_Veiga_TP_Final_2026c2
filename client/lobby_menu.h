#ifndef LOBBY_MENU_H
#define LOBBY_MENU_H

#include <QDialog>
#include <memory>

namespace Ui {
class LobbyMenu;
}

enum class LobbyMode { CREATE, JOIN };

// Primera pantalla del lobby: elegir entre crear una partida o unirse a una.
class LobbyMenu: public QDialog {
    Q_OBJECT

    std::unique_ptr<Ui::LobbyMenu> ui;
    LobbyMode modo = LobbyMode::CREATE;

private slots:
    void on_botonCrear_clicked();
    void on_botonUnirse_clicked();

public:
    explicit LobbyMenu(QWidget* parent = nullptr);
    ~LobbyMenu() override;

    LobbyMode get_mode() const { return modo; }
};

#endif
