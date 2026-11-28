#ifndef LOCAL_GAMES_H
#define LOCAL_GAMES_H

#include <string>
#include <vector>

#include "../../common/messages/lobby.h"

// Las partidas en las que estuvo este cliente, guardadas en un archivo local.
// No hay cuentas: el cliente anota en qué partida entró (su código) y con qué
// personaje, y para retomar le pregunta al server cuáles siguen existiendo.
// Así cada uno ve solo sus partidas, y no las de todos los del server.
//
// Si no se puede leer o escribir el archivo, no es un error: la lista queda
// vacía o no se guarda (se pierde solo la comodidad de retomar).
class LocalGames {
    std::string ruta;

    void save(const std::vector<SavedGameQuery>& partidas) const;

public:
    // `ruta`: el archivo (ver local_games_file). Vacía: no se guarda nada.
    explicit LocalGames(std::string ruta);

    // Las anotadas, de la última en la que entré a la más vieja.
    std::vector<SavedGameQuery> load() const;

    // Anota que entré a esa partida con ese personaje: queda primera (si ya
    // estaba, se mueve).
    void remember(const SavedGameQuery& partida) const;

    // Borra las anotadas que el server dijo que ya no existen: quedan solo las
    // que vinieron en su respuesta.
    void keep_only(const std::vector<SavedGameInfo>& existentes) const;
};

// Dónde se guarda: partidas.json en la carpeta de configuración del usuario
// (~/.config/<juego>/, junto a client.toml). Vacía si no hay HOME.
std::string local_games_file();

#endif
