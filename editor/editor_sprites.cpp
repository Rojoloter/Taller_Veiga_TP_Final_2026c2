#include "editor_sprites.h"

#include <QRect>
#include <QString>
#include <map>
#include <tuple>
#include <utility>

#include "../common/resources_path.h"

// TODO: constantes de rutas.

namespace {

// Dónde está un sprite: archivo dentro de assets/ y recorte (vacío = imagen entera).
struct SpriteRef {
    QString file;
    QRect rect;
};

// tablas de referencia de sprites, para recortar y escalar. Se cargan una sola vez.

SpriteRef ground_ref(GroundType type) {
    const QString town = "Misc/town.png";
    switch (type) {
        case GroundType::GRASS:
            return {town, QRect(32, 32, 16, 16)};
        case GroundType::DIRT:
            return {town, QRect(160, 128, 16, 16)};
        case GroundType::WATER:
            return {town, QRect(192, 304, 16, 16)};
        case GroundType::PATH:
            return {town, QRect(208, 256, 16, 16)};
        case GroundType::STONE:
            return {"Caverns/Environment/Dungeon_Tileset.png", QRect(96, 0, 16, 16)};
        case GroundType::WALL:
            return {"Caverns/Environment/Dungeon_Tileset.png", QRect(32, 0, 16, 16)};
    }
    return {};
}

SpriteRef object_ref(ObjectType type) {
    const QString town = "Market/World/StradewValley/PelicanTown_Buildings.png";
    const QString dungeon = "Caverns/Environment/Dungeon_Tileset.png";
    switch (type) {
        case ObjectType::CABIN:
            return {"Farm/Environment/House.png", QRect(144, 2, 80, 96)};
        case ObjectType::MARKET:
            return {town, QRect(80, 176, 160, 144)};
        case ObjectType::COMMUNITY_CENTER:
            return {town, QRect(192, 640, 192, 160)};
        case ObjectType::PIERRE:
            return {"Market/NPCs/NPC_Pierre.png", QRect(0, 0, 16, 32)};
        case ObjectType::MARNIE:
            return {"Market/NPCs/NPC_Marnie.png", QRect(0, 0, 16, 32)};
        case ObjectType::CLINT:
            return {"Market/NPCs/NPC_Clint.png", QRect(0, 0, 16, 32)};
        case ObjectType::ROBIN:
            return {"Market/NPCs/NPC_Robin.png", QRect(0, 0, 16, 32)};
        case ObjectType::STAIRS:
            return {dungeon, QRect(144, 48, 16, 16)};
        case ObjectType::TREE:
            return {"Misc/tree1/tree1.png", QRect()};
        case ObjectType::ROCK:
            return {"Misc/rock.png", QRect()};
        case ObjectType::MINE_ENTRANCE:
            return {dungeon, QRect(96, 48, 16, 16)};
        case ObjectType::CAVE_EXIT:
            return {dungeon, QRect(128, 48, 16, 16)};
        case ObjectType::SPIKES:
            return {"Caverns/items and trap_animation/peaks/peaks_1.png", QRect()};
        case ObjectType::FLAMETHROWER:
            return {"Caverns/items and trap_animation/flamethrower/flamethrower_1_1.png", QRect()};
        case ObjectType::ENEMY_SPAWN:
            return {"Caverns/Enemies/Skull/Idle/v1/skull_v1_1.png", QRect()};
        case ObjectType::ORE_SPAWN:
            return {"Caverns/Mining/ore.png", QRect(3, 33, 28, 28)};
        case ObjectType::FARM_GATE:
        case ObjectType::TOWN_GATE:
        case ObjectType::CABIN_EXIT:
            return {};  // sin sprite: se dibuja el recuadro con el nombre
    }
    return {};
}

// Imagen completa de un archivo, cargada una sola vez.
const QPixmap& load(const QString& file) {
    static std::map<QString, QPixmap> cache;
    auto it = cache.find(file);
    if (it == cache.end()) {
        it = cache.emplace(file, QPixmap(QString::fromStdString(resources_path()) + file)).first;
    }
    return it->second;
}

// Recorta y escala un sprite
QPixmap cut(const SpriteRef& ref, int width, int height) {
    if (ref.file.isEmpty()) {
        return QPixmap();
    }
    const QPixmap& source = load(ref.file);
    if (source.isNull()) {
        return QPixmap();  // no se encontró el archivo
    }
    const QPixmap piece = ref.rect.isNull() ? source : source.copy(ref.rect);
    return piece.scaled(width, height, Qt::IgnoreAspectRatio, Qt::FastTransformation);
}

}  // namespace

QPixmap ground_sprite(GroundType type, int size) {
    static std::map<std::pair<int, int>, QPixmap> cache;
    const auto key = std::make_pair(static_cast<int>(type), size);
    auto it = cache.find(key);
    if (it == cache.end()) {
        it = cache.emplace(key, cut(ground_ref(type), size, size)).first;
    }
    return it->second;
}

QPixmap object_sprite(ObjectType type, int width, int height) {
    static std::map<std::tuple<int, int, int>, QPixmap> cache;
    const auto key = std::make_tuple(static_cast<int>(type), width, height);
    auto it = cache.find(key);
    if (it == cache.end()) {
        it = cache.emplace(key, cut(object_ref(type), width, height)).first;
    }
    return it->second;
}
