#ifndef ZONE_VIEW_H
#define ZONE_VIEW_H

#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QMouseEvent>
#include <QPoint>
#include <QWheelEvent>
#include <optional>

#include "../common/map/map.h"

// Dibuja una Zone del mapa y la edita
// No es dueña de la zona: la zona vive en el Map de la ventana.
class ZoneView: public QGraphicsView {
    Q_OBJECT
    Zone& zone;
    const GroundType& brush;  // tipo de suelo elegido en la paleta
    QGraphicsScene scene;

    // Casilla bajo un punto de la vista, o nullopt si cae fuera de la zona.
    std::optional<QPoint> tile_at(const QPoint& view_pos) const;
    // Clic izquierdo: pinta el suelo. Clic derecho: borra el objeto.
    void paint(QMouseEvent* event);

public:
    ZoneView(Zone& zone, const GroundType& brush, QWidget* parent = nullptr);

    // Vuelve a dibujar todo a partir del modelo.
    void refresh();

    Zone& get_zone();

signals:
    // Se emite cada vez que el usuario modifica la zona.
    void changed();

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragMoveEvent(QDragMoveEvent* event) override;
    void dropEvent(QDropEvent* event) override;
};

#endif
