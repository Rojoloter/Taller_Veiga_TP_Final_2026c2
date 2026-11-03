#include "zone_view.h"

#include <exception>

#include <QBrush>
#include <QByteArray>
#include <QGraphicsSimpleTextItem>
#include <QMessageBox>
#include <QMimeData>
#include <QPen>
#include <QGraphicsPixmapItem>

#include "editor_catalog.h"
#include "editor_sprites.h"

namespace {
    constexpr int TILE_SIZE = 16;
    constexpr double INITIAL_ZOOM = 1.0;
    constexpr double ZOOM_STEP = 1.15;
    constexpr double MIN_ZOOM = 0.4;
    constexpr double MAX_ZOOM = 6.0;
    }

ZoneView::ZoneView(Zone& zone, const GroundType& brush, QWidget* parent):
        QGraphicsView(parent), zone(zone), brush(brush) {
    setScene(&scene);
    setAcceptDrops(true);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);  // el zoom va hacia el mouse
    scale(INITIAL_ZOOM, INITIAL_ZOOM);
    refresh();
}

// TODO:
// Vacía la escena y la vuelve a dibujar entera a partir del modelo. Es simple y
// nunca queda desincronizado, pero cada cambio recrea todos los elementos.
// si con zonas grandes se nota lento, redibujar solo la casilla que cambió
// (guardar el elemento de cada casilla y cambiarle el pixmap en paint).
void ZoneView::refresh() {
    scene.clear();
    const int width_px = zone.get_width() * TILE_SIZE;
    const int height_px = zone.get_height() * TILE_SIZE;

    // Suelo: el sprite si existe; si no, el color de reemplazo.
    for (int16_t y = 0; y < zone.get_height(); ++y) {
        for (int16_t x = 0; x < zone.get_width(); ++x) {
            const GroundType type = zone.get_ground(x, y);
            const QPixmap sprite = ground_sprite(type, TILE_SIZE);
            if (sprite.isNull()) {
                scene.addRect(x * TILE_SIZE, y * TILE_SIZE, TILE_SIZE, TILE_SIZE, QPen(Qt::NoPen),
                              QBrush(ground_color(type)));
            } else {
                scene.addPixmap(sprite)->setPos(x * TILE_SIZE, y * TILE_SIZE);
            }
        }
    }

    // Grilla semitransparente para identificar casillas
    const QPen grid_pen(QColor(0, 0, 0, 40));
    for (int x = 0; x <= zone.get_width(); ++x) {
        scene.addLine(x * TILE_SIZE, 0, x * TILE_SIZE, height_px, grid_pen);
    }
    for (int y = 0; y <= zone.get_height(); ++y) {
        scene.addLine(0, y * TILE_SIZE, width_px, y * TILE_SIZE, grid_pen);
    }

    // Objetos, del tamaño que ocupan con sus sprites.
    for (const MapObject& object: zone.get_objects()) {
        const ObjectSize size = object_size(object.type);
        const int w = size.width * TILE_SIZE;
        const int h = size.height * TILE_SIZE;
        const QPixmap sprite = object_sprite(object.type, w, h);
        if (sprite.isNull()) {
            scene.addRect(object.x * TILE_SIZE + 1, object.y * TILE_SIZE + 1, w - 2, h - 2,
                          QPen(Qt::black), QBrush(QColor(240, 220, 160)));
            scene.addSimpleText(object_name(object.type))
                    ->setPos(object.x * TILE_SIZE + 3, object.y * TILE_SIZE + 3);
        } else {
            scene.addPixmap(sprite)->setPos(object.x * TILE_SIZE, object.y * TILE_SIZE);
        }
    }

    scene.setSceneRect(0, 0, width_px, height_px);
}

std::optional<QPoint> ZoneView::tile_at(const QPoint& view_pos) const {
    const QPointF scene_pos = mapToScene(view_pos);
    if (scene_pos.x() < 0 || scene_pos.y() < 0) {
        return std::nullopt;
    }
    const int x = static_cast<int>(scene_pos.x()) / TILE_SIZE;
    const int y = static_cast<int>(scene_pos.y()) / TILE_SIZE;
    if (x >= zone.get_width() || y >= zone.get_height()) {
        return std::nullopt;
    }
    return QPoint(x, y);
}

void ZoneView::paint(QMouseEvent* event) {
    const std::optional<QPoint> tile = tile_at(event->position().toPoint());
    if (!tile) {
        return;
    }
    const auto x = static_cast<int16_t>(tile->x());
    const auto y = static_cast<int16_t>(tile->y());
    if (event->buttons() & Qt::LeftButton) {
        if (zone.get_ground(x, y) == brush) {
            return;  // ya tenía ese suelo
        }
        zone.set_ground(x, y, brush);
    } else if (event->buttons() & Qt::RightButton) {
        if (!zone.object_at(x, y)) {
            return;  // no había nada que borrar
        }
        zone.remove_object(x, y);
    } else {
        return;
    }
    refresh();
    emit changed();
}

Zone& ZoneView::get_zone() { return zone; }

void ZoneView::mousePressEvent(QMouseEvent* event) { paint(event); }

void ZoneView::mouseMoveEvent(QMouseEvent* event) {
    if (event->buttons() != Qt::NoButton) {  // solo mientras haya un botón apretado
        paint(event);
    }
}

void ZoneView::wheelEvent(QWheelEvent* event) {
    if (!(event->modifiers() & Qt::ControlModifier)) {
        QGraphicsView::wheelEvent(event);  // sin Ctrl: el scroll normal
        return;
    }
    const double factor = event->angleDelta().y() > 0 ? ZOOM_STEP : 1.0 / ZOOM_STEP;
    const double next = transform().m11() * factor;  // m11 = escala horizontal actual
    if (next < MIN_ZOOM || next > MAX_ZOOM) {
        return;
    }
    scale(factor, factor);
    event->accept();
}

// tres eventos para el drag and drop
void ZoneView::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasFormat(OBJECT_MIME_TYPE)) {
        event->acceptProposedAction();
    }
}

void ZoneView::dragMoveEvent(QDragMoveEvent* event) {
    if (event->mimeData()->hasFormat(OBJECT_MIME_TYPE)) {
        event->acceptProposedAction();
    }
}

void ZoneView::dropEvent(QDropEvent* event) {
    const std::optional<QPoint> tile = tile_at(event->position().toPoint());
    const QByteArray data = event->mimeData()->data(OBJECT_MIME_TYPE);
    if (!tile || data.isEmpty()) {
        return;
    }
    const MapObject object{static_cast<ObjectType>(data.at(0)), static_cast<int16_t>(tile->x()),
                           static_cast<int16_t>(tile->y())};
    try {
        zone.add_object(object);
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "No se puede colocar", e.what());
        return;
    }
    event->acceptProposedAction();
    refresh();
    emit changed();
}
