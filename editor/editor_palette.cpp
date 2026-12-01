#include "editor_palette.h"

#include <QByteArray>
#include <QFont>
#include <QIcon>
#include <QLabel>
#include <QListWidgetItem>
#include <QScrollArea>
#include <QSize>
#include <QVBoxLayout>
#include <utility>
#include <vector>

#include "editor_catalog.h"
#include "editor_sprites.h"

namespace {

constexpr int COLUMNS = 3;
constexpr int CELL_WIDTH = 80;
constexpr int CELL_HEIGHT = 72;
constexpr int ICON_SIZE = 40;
constexpr int SOURCE_TILE = 16;  // tamaño de un tile en los assets

// Deja una lista como grilla de íconos fija, con la altura justa para sus ítems.
void make_grid(QListWidget* list, int item_count) {
    list->setViewMode(QListView::IconMode);
    list->setMovement(QListView::Static);  // los ítems no se reacomodan al arrastrar
    list->setResizeMode(QListView::Adjust);
    list->setWrapping(true);
    list->setWordWrap(true);
    list->setIconSize(QSize(ICON_SIZE, ICON_SIZE));
    list->setGridSize(QSize(CELL_WIDTH, CELL_HEIGHT));
    list->setFrameShape(QFrame::NoFrame);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    const int rows = (item_count + COLUMNS - 1) / COLUMNS;
    list->setFixedHeight(rows * CELL_HEIGHT + 4);
}

QLabel* section_title(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    QFont font = label->font();
    font.setBold(true);
    label->setFont(font);
    return label;
}

}  // namespace

ObjectList::ObjectList(const std::vector<ObjectType>& types, QWidget* parent): QListWidget(parent) {
    for (ObjectType type: types) {
        auto* item = new QListWidgetItem(object_name(type), this);
        item->setData(Qt::UserRole, static_cast<int>(type));
        const ObjectSize size = object_size(type);
        item->setIcon(
                QIcon(object_sprite(type, size.width * SOURCE_TILE, size.height * SOURCE_TILE)));
    }
    make_grid(this, static_cast<int>(types.size()));

    // Después de make_grid: setMovement(Static) desactiva el drag, así que se vuelve a activar.
    setDragEnabled(true);
    setDragDropMode(QAbstractItemView::DragOnly);
}

QMimeData* ObjectList::mimeData(const QList<QListWidgetItem*>& items) const {
    auto* data = new QMimeData();
    if (!items.isEmpty()) {
        const char type = static_cast<char>(items.first()->data(Qt::UserRole).toInt());
        data->setData(OBJECT_MIME_TYPE, QByteArray(1, type));
    }
    return data;
}

int Palette::min_width() { return COLUMNS * CELL_WIDTH + 40; }

Palette::Palette(QWidget* parent): QWidget(parent) {
    // El contenido va dentro de un QScrollArea por si no entra en la pantalla.
    auto* content = new QWidget();
    auto* layout = new QVBoxLayout(content);

    // Suelo
    layout->addWidget(section_title("Suelo", content));
    auto* grounds = new QListWidget(content);
    for (GroundType type: all_ground_types()) {
        auto* item = new QListWidgetItem(ground_name(type), grounds);
        item->setData(Qt::UserRole, static_cast<int>(type));
        const QPixmap sprite = ground_sprite(type, ICON_SIZE);
        if (sprite.isNull()) {
            QPixmap swatch(ICON_SIZE, ICON_SIZE);  // sin sprite: un cuadrado del color
            swatch.fill(ground_color(type));
            item->setIcon(QIcon(swatch));
        } else {
            item->setIcon(QIcon(sprite));
        }
    }
    make_grid(grounds, static_cast<int>(all_ground_types().size()));
    grounds->setCurrentRow(0);
    connect(grounds, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* item) {
        if (item) {
            emit ground_selected(static_cast<GroundType>(item->data(Qt::UserRole).toInt()));
        }
    });
    layout->addWidget(grounds);

    // Objetos, agrupados por la zona donde se pueden poner.
    const std::vector<std::pair<QString, std::vector<ObjectType>>> groups = {
            {"Cualquier zona", {ObjectType::TREE, ObjectType::ROCK}},
            {"Granja", {ObjectType::CABIN, ObjectType::FARM_GATE}},
            {"Pueblo",
             {ObjectType::MARKET, ObjectType::COMMUNITY_CENTER, ObjectType::PIERRE,
              ObjectType::MARNIE, ObjectType::CLINT, ObjectType::ROBIN, ObjectType::TOWN_GATE,
              ObjectType::MINE_ENTRANCE}},
            {"Caverna",
             {ObjectType::STAIRS, ObjectType::CAVE_EXIT, ObjectType::SPIKES,
              ObjectType::FLAMETHROWER, ObjectType::ENEMY_SPAWN, ObjectType::ORE_SPAWN}},
    };
    for (const auto& [title, types]: groups) {
        layout->addWidget(section_title(title, content));
        layout->addWidget(new ObjectList(types, content));
    }

    layout->addStretch();
    layout->addWidget(new QLabel("Clic: pintar · Arrastrar: colocar\n"
                                 "Clic derecho: borrar · Ctrl + rueda: zoom",
                                 content));

    auto* scroll = new QScrollArea(this);
    scroll->setWidget(content);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(scroll);
}
