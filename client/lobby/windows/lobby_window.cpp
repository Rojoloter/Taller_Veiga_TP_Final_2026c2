#include "lobby_window.h"

#include <QMessageBox>
#include <exception>
#include <string>
#include <vector>

#include "../../../common/messages/lobby.h"
#include "../../../common/network/byte_io.h"
#include "../local_games.h"
#include "../saved_games.h"

#include "character_window.h"
#include "resume_window.h"
#include "ui_lobby_window.h"

namespace {
// El mapa que el server usa si no se elige ninguno: se deja elegido de entrada.
const char* const MAPA_POR_DEFECTO = "default";
}  // namespace

LobbyWindow::LobbyWindow(Lobby& lobby_, LobbyMode modo_, const Character& personaje_,
                         const std::vector<std::string>& mapas, QWidget* parent):
        QDialog(parent),
        ui(std::make_unique<Ui::LobbyWindow>()),
        lobby(lobby_),
        modo(modo_),
        personaje(personaje_) {
    ui->setupUi(this);

    const bool crear = (modo == LobbyMode::CREATE);
    setWindowTitle(crear ? "Crear partida" : "Unirse a una partida");
    ui->botonConfirmar->setText(crear ? "Crear partida" : "Unirse");

    ui->etiquetaPartida->setVisible(crear);
    ui->inputPartida->setVisible(crear);
    ui->etiquetaMundo->setVisible(crear);
    ui->comboMundo->setVisible(crear);
    ui->etiquetaCodigo->setVisible(!crear);
    ui->inputCodigo->setVisible(!crear);
    if (crear) {
        show_maps(mapas);
    }
}

void LobbyWindow::show_maps(const std::vector<std::string>& mapas) {
    ui->comboMundo->clear();
    for (const std::string& mapa: mapas) {
        ui->comboMundo->addItem(QString::fromStdString(mapa));
    }
    const int por_defecto = ui->comboMundo->findText(MAPA_POR_DEFECTO);
    if (por_defecto >= 0) {
        ui->comboMundo->setCurrentIndex(por_defecto);
    }
    ui->botonConfirmar->setEnabled(!mapas.empty());
    if (mapas.empty()) {
        ui->etiquetaError->setText("El servidor no tiene mapas para crear una partida.");
    }
}

LobbyWindow::~LobbyWindow() = default;

void LobbyWindow::on_botonConfirmar_clicked() {
    try {
        if (modo == LobbyMode::CREATE) {
            const LobbyResult r =
                    lobby.create_game(ui->inputPartida->text().trimmed().toStdString(), personaje,
                                      ui->comboMundo->currentText().toStdString());
            if (!r.ok) {
                // Puede que el mapa ya no esté (lo borraron): se vuelve a pedir la
                // lista para elegir otro. show_maps no pisa el error si hay mapas.
                show_maps(lobby.list_maps());
            }
            handle_result(r);
        } else {
            handle_result(lobby.join_game(ui->inputCodigo->text().trimmed().toUpper().toStdString(),
                                          personaje));
        }
    } catch (const ConnectionClosed&) {
        QMessageBox::critical(this, "Error", "Se perdió la conexión con el servidor.");
        done(CONNECTION_LOST);
    } catch (const std::exception& e) {
        // El server respondió algo inesperado: ya no se puede confiar en el
        // protocolo, así que también se descarta la conexión.
        QMessageBox::critical(this, "Error",
                              QString("Error de comunicación con el servidor: %1").arg(e.what()));
        done(CONNECTION_LOST);
    }
}

void LobbyWindow::on_botonVolver_clicked() { done(CODIGO_VOLVER); }

void LobbyWindow::handle_result(const LobbyResult& r) {
    if (!r.ok) {
        ui->etiquetaError->setText(QString::fromStdString(r.error));
        return;
    }
    // El código de invitación no se muestra acá: está en el panel de
    // configuración del juego (ESC → Código Multiplayer), como pide el enunciado.
    resultado = r;
    accept();
}

LobbyOutcome run_lobby(Lobby& lobby, LobbyResult& resultado) {
    while (true) {
        LobbyMenu menu;
        if (menu.exec() != QDialog::Accepted) {
            return LobbyOutcome::CANCELLED;
        }

        // Mis partidas: las anotadas en este cliente (no hay cuentas).
        const LocalGames mias(local_games_file());

        if (menu.get_mode() == LobbyMode::RESUME) {
            std::vector<SavedGame> partidas;
            try {
                // Se le pregunta al server cuáles de las anotadas siguen existiendo;
                // las que no, se esconden y se borran de la lista local.
                const std::vector<SavedGameQuery> anotadas = mias.load();
                const std::vector<SavedGameInfo> existentes =
                        anotadas.empty() ? std::vector<SavedGameInfo>{} :
                                           lobby.list_saved_games(anotadas);
                mias.keep_only(existentes);
                partidas = to_saved_games(existentes);
            } catch (const LobbyRefused& e) {
                // El server no pudo leerlas, pero la conexión sigue: se vuelve al menú.
                QMessageBox::warning(nullptr, "Retomar partida", e.what());
                continue;
            } catch (const ConnectionClosed&) {
                QMessageBox::critical(nullptr, "Error", "Se perdió la conexión con el servidor.");
                return LobbyOutcome::CONNECTION_LOST;
            } catch (const std::exception& e) {
                QMessageBox::critical(
                        nullptr, "Error",
                        QString("Error de comunicación con el servidor: %1").arg(e.what()));
                return LobbyOutcome::CONNECTION_LOST;
            }
            ResumeWindow retomar(lobby, partidas);
            const int salida = retomar.exec();
            if (salida == QDialog::Accepted) {
                resultado = retomar.get_result();
                // Queda primera en la lista, por ser la última en la que entré.
                mias.remember({resultado.codigo, retomar.get_character().nombre});
                return LobbyOutcome::JOINED;
            }
            if (salida == ResumeWindow::CONNECTION_LOST) {
                return LobbyOutcome::CONNECTION_LOST;
            }
            continue;  // Al volver (o cerrarla) se vuelve al menú.
        }

        CharacterWindow personalizacion;
        const int salida = personalizacion.exec();
        if (salida == CharacterWindow::CODIGO_VOLVER) {
            continue;
        }
        if (salida != QDialog::Accepted) {
            return LobbyOutcome::CANCELLED;
        }

        // Para crear hay que elegir el mapa: se piden antes de abrir el formulario.
        std::vector<std::string> mapas;
        if (menu.get_mode() == LobbyMode::CREATE) {
            try {
                mapas = lobby.list_maps();
            } catch (const ConnectionClosed&) {
                QMessageBox::critical(nullptr, "Error", "Se perdió la conexión con el servidor.");
                return LobbyOutcome::CONNECTION_LOST;
            } catch (const std::exception& e) {
                QMessageBox::critical(
                        nullptr, "Error",
                        QString("Error de comunicación con el servidor: %1").arg(e.what()));
                return LobbyOutcome::CONNECTION_LOST;
            }
        }
        LobbyWindow formulario(lobby, menu.get_mode(), personalizacion.get_character(), mapas);
        switch (formulario.exec()) {
            case LobbyWindow::CODIGO_VOLVER:
                continue;
            case LobbyWindow::CONNECTION_LOST:
                return LobbyOutcome::CONNECTION_LOST;
            case QDialog::Accepted:
                resultado = formulario.get_result();
                // Se anota, para poder retomarla después (creada o unida con código).
                mias.remember({resultado.codigo, personalizacion.get_character().nombre});
                return LobbyOutcome::JOINED;
            default:
                return LobbyOutcome::CANCELLED;
        }
    }
}
