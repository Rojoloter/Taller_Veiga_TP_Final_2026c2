#ifndef EDITOR_CATALOG_H
#define EDITOR_CATALOG_H

#include <QColor>
#include <QString>
#include <vector>

#include "../common/map/map.h"

// Cómo muestra el editor cada tipo del mapa. Cuando se agrega un tipo al enum,
// se agrega acá también.

// Formato de los datos del drag and drop de objetos desde la paleta.
inline constexpr char OBJECT_MIME_TYPE[] = "application/x-taller-map-object";

// Nombres para mostrar en el editor.
const std::vector<GroundType>& all_ground_types();

QString ground_name(GroundType type);
QColor ground_color(GroundType type);
QString object_name(ObjectType type);

#endif
