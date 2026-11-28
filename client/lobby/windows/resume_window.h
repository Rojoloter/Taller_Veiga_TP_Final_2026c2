#ifndef RESUME_WINDOW_H
#define RESUME_WINDOW_H

#include <QDialog>
#include <memory>
#include <vector>

#include "../lobby.h"
#include "../saved_games.h"

namespace Ui {
class ResumeWindow;
}

// Pantalla de retomar partida: lista los personajes de las partidas guardadas
// con el nombre de la partida, el nombre y la imagen del personaje, y si es
// multijugador. Retomar uno es unirse a su partida con su código y su nombre
// (el server la carga del archivo si no estaba abierta).
class ResumeWindow: public QDialog {
    Q_OBJECT

public:
    // Códigos de salida además de Accepted (entró) y Rejected (se cerró).
    static constexpr int CODIGO_VOLVER = 2;    // Volver al LobbyMenu.
    static constexpr int CONNECTION_LOST = 3;  // Se cayó la conexión con el server.

private:
    std::unique_ptr<Ui::ResumeWindow> ui;
    Lobby& lobby;
    std::vector<SavedGame> partidas;
    LobbyResult resultado{false, 0, "", ""};
    Character elegido{"", Hairstyle::BALD};  // Con el que se retomó (válido si entró).

    // Llena la tabla con las partidas guardadas.
    void show_games(const std::vector<SavedGame>& partidas);

private slots:
    void on_botonRetomar_clicked();
    void on_botonVolver_clicked();

public:
    ResumeWindow(Lobby& lobby_, const std::vector<SavedGame>& partidas_, QWidget* parent = nullptr);
    ~ResumeWindow() override;

    const LobbyResult& get_result() const { return resultado; }
    const Character& get_character() const { return elegido; }
};

#endif
