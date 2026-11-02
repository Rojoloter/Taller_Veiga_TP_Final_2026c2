#ifndef RESUME_WINDOW_H
#define RESUME_WINDOW_H

#include <QDialog>
#include <memory>
#include <vector>

#include "../saved_games.h"

namespace Ui {
class ResumeWindow;
}

// Pantalla de retomar partida: lista las partidas guardadas con el nombre de la
// partida, el nombre y la imagen del personaje, y si es multijugador.
// Por ahora es solo visual: el server todavía no guarda partidas, así que
// "Retomar" avisa que no está disponible.
class ResumeWindow: public QDialog {
    Q_OBJECT

    std::unique_ptr<Ui::ResumeWindow> ui;

    // Llena la tabla con las partidas guardadas.
    void show_games(const std::vector<SavedGame>& partidas);

private slots:
    void on_botonRetomar_clicked();
    void on_botonVolver_clicked();

public:
    explicit ResumeWindow(const std::vector<SavedGame>& partidas, QWidget* parent = nullptr);
    ~ResumeWindow() override;
};

#endif
