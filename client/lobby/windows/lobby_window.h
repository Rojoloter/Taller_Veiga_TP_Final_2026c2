#ifndef LOBBY_WINDOW_H
#define LOBBY_WINDOW_H

#include <QDialog>
#include <memory>

#include "../../character/character.h"
#include "../lobby.h"

#include "lobby_menu.h"

namespace Ui {
class LobbyWindow;
}

// Última pantalla del lobby: el formulario para crear o unirse a una partida
// (según el modo elegido en el LobbyMenu), con el personaje ya elegido. Al
// crear se elige además el mundo; al unirse no, porque la granja ya existe.
// Solo llama a Lobby y muestra el resultado.
class LobbyWindow: public QDialog {
    Q_OBJECT

public:
    // Códigos de salida además de Accepted (entró) y Rejected (se cerró).
    static constexpr int CODIGO_VOLVER = 2;    // Volver al LobbyMenu.
    static constexpr int CONNECTION_LOST = 3;  // Se cayó la conexión con el server.

private:
    std::unique_ptr<Ui::LobbyWindow> ui;
    Lobby& lobby;
    LobbyMode modo;
    Character personaje;
    LobbyResult resultado{false, 0, "", ""};

    // Muestra el error y deja reintentar, o cierra la ventana si el cliente
    // entró a la partida.
    void handle_result(const LobbyResult& r);

private slots:
    void on_botonConfirmar_clicked();
    void on_botonVolver_clicked();

public:
    LobbyWindow(Lobby& lobby_, LobbyMode modo_, const Character& personaje_,
                QWidget* parent = nullptr);
    ~LobbyWindow() override;

    const LobbyResult& get_result() const { return resultado; }
};

// Cómo terminaron las pantallas del lobby.
enum class LobbyOutcome { JOINED, CANCELLED, CONNECTION_LOST };

// Muestra las pantallas del lobby (menú, personalización del personaje y
// formulario, o la lista de partidas guardadas, con ida y vuelta) hasta que el
// usuario entra a una partida, cierra las ventanas o se cae la conexión.
// Si devuelve JOINED, `resultado` tiene los datos de la partida.
LobbyOutcome run_lobby(Lobby& lobby, LobbyResult& resultado);

#endif
