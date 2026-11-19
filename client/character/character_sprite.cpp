#include "character_sprite.h"

#include <QPainter>
#include <QRect>
#include <QString>
#include <string>

#include "../../common/resources_path.h"

namespace {
// Recorte del personaje en cada frame de los strips (character_strips.h).
const QRect CHARACTER_AREA(CHARACTER_AREA_X, CHARACTER_AREA_Y, CHARACTER_AREA_SIZE,
                           CHARACTER_AREA_SIZE);
}  // namespace

QPixmap character_frame(Hairstyle peinado, int frame, int escala) {
    const QRect origen =
            CHARACTER_AREA.translated((frame % CHARACTER_IDLE_FRAMES) * CHARACTER_FRAME_WIDTH, 0);

    QPixmap personaje(CHARACTER_AREA.size());
    personaje.fill(Qt::transparent);
    {
        QPainter pintor(&personaje);
        // QPixmap guarda en caché las imágenes ya cargadas, así que pedirlas en
        // cada frame no vuelve a leer el archivo.
        pintor.drawPixmap(personaje.rect(),
                          QPixmap(QString::fromStdString(
                                  resource(character_body_strip(CharacterAnimation::IDLE)))),
                          origen);
        const std::string capa = character_hair_strip(peinado, CharacterAnimation::IDLE);
        if (!capa.empty()) {
            pintor.drawPixmap(personaje.rect(), QPixmap(QString::fromStdString(resource(capa))),
                              origen);
        }
    }
    return personaje.scaled(personaje.size() * escala, Qt::KeepAspectRatio, Qt::FastTransformation);
}
