#ifndef LOBBY_STYLE_H
#define LOBBY_STYLE_H

#include <QApplication>

// Le da a todas las pantallas del lobby la estética del juego (pergamino y
// madera en vez de los grises de Qt), con la hoja de estilo
// assets/ui/lobby.qss. Si el archivo no está, las pantallas quedan con el
// estilo de Qt: no es un error que impida jugar.
void apply_lobby_style(QApplication& app);

#endif
