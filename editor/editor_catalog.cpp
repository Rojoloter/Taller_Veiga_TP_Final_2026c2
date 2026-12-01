#include "editor_catalog.h"

const std::vector<GroundType>& all_ground_types() {
    static const std::vector<GroundType> types = {GroundType::GRASS, GroundType::DIRT,
                                                  GroundType::WATER, GroundType::PATH,
                                                  GroundType::STONE, GroundType::WALL};
    return types;
}

QString ground_name(GroundType type) {
    switch (type) {
        case GroundType::GRASS:
            return "Pasto";
        case GroundType::DIRT:
            return "Tierra";
        case GroundType::WATER:
            return "Agua";
        case GroundType::STONE:
            return "Piedra";
        case GroundType::PATH:
            return "Camino";
        case GroundType::WALL:
            return "Pared";
    }
    return "?";
}

// Color de reemplazo, para cuando falta el sprite de un suelo.
QColor ground_color(GroundType type) {
    switch (type) {
        case GroundType::GRASS:
            return QColor(106, 170, 80);
        case GroundType::DIRT:
            return QColor(150, 110, 70);
        case GroundType::WATER:
            return QColor(70, 130, 200);
        case GroundType::STONE:
            return QColor(130, 130, 130);
        case GroundType::PATH:
            return QColor(118, 133, 159);
        case GroundType::WALL:
            return QColor(100, 100, 100);
    }
    return Qt::black;
}

QString object_name(ObjectType type) {
    switch (type) {
        case ObjectType::CABIN:
            return "Cabaña";
        case ObjectType::MARKET:
            return "Mercado";
        case ObjectType::COMMUNITY_CENTER:
            return "Centro comunitario";
        case ObjectType::PIERRE:
            return "Pierre";
        case ObjectType::MARNIE:
            return "Marnie";
        case ObjectType::CLINT:
            return "Clint";
        case ObjectType::ROBIN:
            return "Robin";
        case ObjectType::STAIRS:
            return "Escalera";
        case ObjectType::TREE:
            return "Árbol";
        case ObjectType::ROCK:
            return "Roca";
        case ObjectType::FARM_GATE:
            return "Salida al pueblo";
        case ObjectType::TOWN_GATE:
            return "Salida a la granja";
        case ObjectType::MINE_ENTRANCE:
            return "Entrada a la mina";
        case ObjectType::CAVE_EXIT:
            return "Salida de la mazmorra";
        case ObjectType::SPIKES:
            return "Pinches";
        case ObjectType::FLAMETHROWER:
            return "Lanzallamas";
        case ObjectType::ENEMY_SPAWN:
            return "Spawn de enemigos";
        case ObjectType::ORE_SPAWN:
            return "Spawn de minerales";
        case ObjectType::CABIN_EXIT:
            return "Salida de la cabaña";
    }
    return "?";
}
