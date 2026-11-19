#ifndef CHARACTER_WINDOW_H
#define CHARACTER_WINDOW_H

#include <QDialog>
#include <QTimer>
#include <cstddef>
#include <memory>

#include "../../character/character.h"

namespace Ui {
class CharacterWindow;
}

// Pantalla de personalización del personaje: nombre y peinado, con una vista
// previa animada. Aparece después de elegir crear o unirse a una partida.
class CharacterWindow: public QDialog {
    Q_OBJECT

public:
    // Código de salida además de Accepted (eligió personaje) y Rejected (se cerró).
    static constexpr int CODIGO_VOLVER = 2;  // Volver al LobbyMenu.

private:
    std::unique_ptr<Ui::CharacterWindow> ui;
    QTimer animacion;
    size_t peinado_actual;  // Índice en ALL_HAIRSTYLES.
    int frame_actual = 0;
    Character personaje{"", Hairstyle::SHORT};

    // Dibuja el frame actual del peinado elegido y muestra su nombre.
    void update_preview();

    // Pasa al peinado siguiente (paso 1) o al anterior (paso -1), dando la vuelta.
    void change_hairstyle(int paso);

private slots:
    void on_botonPeinadoAnterior_clicked();
    void on_botonPeinadoSiguiente_clicked();
    void on_botonContinuar_clicked();
    void on_botonVolver_clicked();
    void advance_frame();

public:
    explicit CharacterWindow(QWidget* parent = nullptr);
    ~CharacterWindow() override;

    const Character& get_character() const { return personaje; }
};

#endif
