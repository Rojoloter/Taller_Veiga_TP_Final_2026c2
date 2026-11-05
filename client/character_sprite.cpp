#include "character_sprite.h"

#include <QPainter>
#include <QRect>
#include <QString>
#include <string>

#include "../common/resources_path.h"

namespace {

// Cada frame de los strips mide 96x64; el personaje ocupa unos 18x19 píxeles
// en el centro. Este recorte cuadrado lo contiene en todos los frames y con
// todos los peinados.
constexpr int FRAME_WIDTH = 96;
const QRect CHARACTER_AREA(36, 16, 24, 24);

// Strip del cuerpo base y de cada capa de peinado, relativos a la carpeta de
// assets.
const char* const BASE_STRIP = "Characters/Generic/IDLE/base_idle_strip9.png";

std::string hairstyle_layer(Hairstyle peinado) {
    switch (peinado) {
        case Hairstyle::BOWL:
            return "Characters/Generic/IDLE/bowlhair_idle_strip9.png";
        case Hairstyle::CURLY:
            return "Characters/Generic/IDLE/curlyhair_idle_strip9.png";
        case Hairstyle::LONG:
            return "Characters/Generic/IDLE/longhair_idle_strip9.png";
        case Hairstyle::MOP:
            return "Characters/Generic/IDLE/mophair_idle_strip9.png";
        case Hairstyle::SHORT:
            return "Characters/Generic/IDLE/shorthair_idle_strip9.png";
        case Hairstyle::SPIKEY:
            return "Characters/Generic/IDLE/spikeyhair_idle_strip9.png";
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
        // QPixmap guarda en caché las imágenes ya cargadas, así que pedirlas en
        // cada frame no vuelve a leer el archivo.
        pintor.drawPixmap(personaje.rect(), QPixmap(QString::fromStdString(resource(BASE_STRIP))),
                          origen);
        const std::string capa = hairstyle_layer(peinado);
        if (!capa.empty()) {
            pintor.drawPixmap(personaje.rect(), QPixmap(QString::fromStdString(resource(capa))),
                              origen);
        }
    }
    return personaje.scaled(personaje.size() * escala, Qt::KeepAspectRatio, Qt::FastTransformation);
}
