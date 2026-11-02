#include "character_sprite.h"

#include <QPainter>
#include <QRect>
#include <QString>

namespace {

// Cada frame de los strips mide 96x64; el personaje ocupa unos 18x19 píxeles
// en el centro. Este recorte cuadrado lo contiene en todos los frames y con
// todos los peinados.
constexpr int FRAME_WIDTH = 96;
const QRect CHARACTER_AREA(36, 16, 24, 24);

// Ruta (dentro de los recursos de Qt) del strip de la capa del peinado.
QString hairstyle_layer(Hairstyle peinado) {
    switch (peinado) {
        case Hairstyle::BOWL:
            return ":/characters/idle/bowlhair.png";
        case Hairstyle::CURLY:
            return ":/characters/idle/curlyhair.png";
        case Hairstyle::LONG:
            return ":/characters/idle/longhair.png";
        case Hairstyle::MOP:
            return ":/characters/idle/mophair.png";
        case Hairstyle::SHORT:
            return ":/characters/idle/shorthair.png";
        case Hairstyle::SPIKEY:
            return ":/characters/idle/spikeyhair.png";
        case Hairstyle::BALD:
            break;
    }
    return "";  // El pelado no tiene capa de pelo.
}

}  // namespace

QPixmap character_frame(Hairstyle peinado, int frame, int escala) {
    const QRect origen =
            CHARACTER_AREA.translated((frame % CHARACTER_IDLE_FRAMES) * FRAME_WIDTH, 0);

    QPixmap personaje(CHARACTER_AREA.size());
    personaje.fill(Qt::transparent);
    {
        QPainter pintor(&personaje);
        pintor.drawPixmap(personaje.rect(), QPixmap(":/characters/idle/base.png"), origen);
        const QString capa = hairstyle_layer(peinado);
        if (!capa.isEmpty()) {
            pintor.drawPixmap(personaje.rect(), QPixmap(capa), origen);
        }
    }
    return personaje.scaled(personaje.size() * escala, Qt::KeepAspectRatio, Qt::FastTransformation);
}
