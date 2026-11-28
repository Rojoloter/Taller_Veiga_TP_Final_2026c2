#ifndef EDITOR_PALETTE_H
#define EDITOR_PALETTE_H

#include <QList>
#include <QListWidget>
#include <QMimeData>
#include <QWidget>
#include <vector>

#include "../common/map/map.h"

// Grilla de objetos que se pueden arrastrar a la zona
class ObjectList: public QListWidget {
    Q_OBJECT

public:
    explicit ObjectList(const std::vector<ObjectType>& types, QWidget* parent = nullptr);

protected:
    QMimeData* mimeData(const QList<QListWidgetItem*>& items) const override;
};

// Panel lateral: tipos de suelo para pintar y objetos (por zona) para arrastrar.
class Palette: public QWidget {
    Q_OBJECT

public:
    explicit Palette(QWidget* parent = nullptr);

    // Ancho mínimo para que entren las columnas de la grilla.
    static int min_width();

signals:
    // Se emite cuando el usuario elige otro tipo de suelo.
    void ground_selected(GroundType type);
};

#endif
