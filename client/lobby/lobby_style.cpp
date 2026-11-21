#include "lobby_style.h"

#include <QFile>
#include <QString>
#include <exception>
#include <iostream>

#include "../../common/resources_path.h"

namespace {

const char* const HOJA_DE_ESTILO = "ui/lobby.qss";

}  // namespace

void apply_lobby_style(QApplication& app) {
    try {
        QFile archivo(QString::fromStdString(resource(HOJA_DE_ESTILO)));
        if (!archivo.open(QIODevice::ReadOnly | QIODevice::Text)) {
            std::cerr << "No se pudo abrir el estilo del lobby" << std::endl;
            return;
        }
        app.setStyleSheet(QString::fromUtf8(archivo.readAll()));
    } catch (const std::exception& e) {
        std::cerr << "Sin estilo para el lobby: " << e.what() << std::endl;
    }
}
