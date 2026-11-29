#include "editor_window.h"

#include <QAction>
#include <QColor>
#include <QDir>
#include <QDockWidget>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QListWidgetItem>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>
#include <exception>

#include "../common/map/map_file.h"

#include "editor_palette.h"

namespace {

// Tamaño con el que arranca una zona nueva (después se cambia en el panel).
constexpr uint16_t ZONE_WIDTH = 40;
constexpr uint16_t ZONE_HEIGHT = 30;
constexpr int MAX_ZONE_SIZE = 200;

const char MAP_FILTER[] = "Mapas (*.json)";

}  // namespace

EditorWindow::EditorWindow(QWidget* parent):
        QMainWindow(parent),
        map(new_map()),
        tabs(new QTabWidget(this)),
        cave_tabs(nullptr),
        name_edit(new QLineEdit(this)) {
    setCentralWidget(tabs);
    build_palette();
    build_world_panel();
    build_menu();
    rebuild_tabs();
    set_dirty(false);
    resize(1100, 650);
}

Map EditorWindow::new_map() {
    Map map{"",
            Zone(ZoneKind::FARM, ZONE_WIDTH, ZONE_HEIGHT),
            Zone(ZoneKind::TOWN, ZONE_WIDTH, ZONE_HEIGHT),
            {}};
    for (size_t i = 0; i < CAVE_LEVELS; ++i) {
        map.cave.push_back(Zone(ZoneKind::CAVE, ZONE_WIDTH, ZONE_HEIGHT));
    }
    return map;
}

// Construcción de la interfaz

void EditorWindow::build_palette() {
    auto* palette = new Palette(this);
    connect(palette, &Palette::ground_selected, this,
            [this](GroundType type) { ground_brush = type; });
    auto* dock = new QDockWidget("Paleta", this);
    dock->setWidget(palette);
    dock->setMinimumWidth(Palette::min_width());
    addDockWidget(Qt::LeftDockWidgetArea, dock);
}

void EditorWindow::build_world_panel() {
    auto* panel = new QWidget(this);
    auto* layout = new QVBoxLayout(panel);

    layout->addWidget(new QLabel("Nombre del mundo", panel));
    layout->addWidget(name_edit);
    connect(name_edit, &QLineEdit::textChanged, this, [this](const QString& text) {
        map.name = text.toStdString();
        set_dirty(true);
    });

    layout->addSpacing(16);
    layout->addWidget(new QLabel("Tamaño de la zona (ancho x alto)", panel));
    width_spin = new QSpinBox(panel);
    height_spin = new QSpinBox(panel);
    width_spin->setRange(1, MAX_ZONE_SIZE);
    height_spin->setRange(1, MAX_ZONE_SIZE);
    auto* apply = new QPushButton("Aplicar", panel);
    connect(apply, &QPushButton::clicked, this, &EditorWindow::on_resize_zone);

    auto* size_row = new QHBoxLayout();
    size_row->addWidget(width_spin);
    size_row->addWidget(new QLabel("x", panel));
    size_row->addWidget(height_spin);
    size_row->addWidget(apply);
    layout->addLayout(size_row);
    auto* fill = new QPushButton("Rellenar zona con el pincel", panel);
    connect(fill, &QPushButton::clicked, this, &EditorWindow::on_fill_zone);
    layout->addWidget(fill);
    layout->addSpacing(16);
    layout->addWidget(new QLabel("Validación", panel));
    validation_summary = new QLabel(panel);
    layout->addWidget(validation_summary);
    validation_list = new QListWidget(panel);
    validation_list->setSelectionMode(QAbstractItemView::NoSelection);
    layout->addWidget(validation_list, 1);

    // Al cambiar de pestaña, los campos muestran el tamaño de esa zona.
    connect(tabs, &QTabWidget::currentChanged, this, &EditorWindow::update_size_fields);

    auto* dock = new QDockWidget("Mundo", this);
    dock->setWidget(panel);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void EditorWindow::build_menu() {
    QMenu* file_menu = menuBar()->addMenu("Archivo");
    QToolBar* toolbar = addToolBar("Archivo");

    // Crea una acción, la agrega al menú (y opcionalmente a la barra) y la conecta.
    auto add_action = [&](const QString& text, QKeySequence shortcut,
                          void (EditorWindow::*handler)(), bool in_toolbar) {
        QAction* action = file_menu->addAction(text);
        action->setShortcut(shortcut);
        connect(action, &QAction::triggered, this, handler);
        if (in_toolbar) {
            toolbar->addAction(action);
        }
    };

    add_action("Nuevo", QKeySequence::New, &EditorWindow::on_new, true);
    add_action("Abrir...", QKeySequence::Open, &EditorWindow::on_open, true);
    add_action("Guardar", QKeySequence::Save, &EditorWindow::on_save, true);
    add_action("Guardar como...", QKeySequence::SaveAs, &EditorWindow::on_save_as, false);
    file_menu->addSeparator();
    const QAction* quit = file_menu->addAction("Salir");
    connect(quit, &QAction::triggered, this, &QWidget::close);
}

ZoneView* EditorWindow::make_view(Zone& zone) {
    auto* view = new ZoneView(zone, ground_brush);
    connect(view, &ZoneView::changed, this, [this]() { set_dirty(true); });
    return view;
}

void EditorWindow::rebuild_tabs() {
    const QSignalBlocker blocker(tabs);  // no avisar cambios de pestaña mientras se rearma
    cave_tabs = nullptr;                 // se borran

    // destruye las pestañas viejas
    while (tabs->count() > 0) {
        QWidget* page = tabs->widget(0);
        tabs->removeTab(0);
        delete page;
    }

    tabs->addTab(make_view(map.farm), "Granja");
    tabs->addTab(make_view(map.town), "Pueblo");

    // Pestaña de la caverna: una sub-pestaña por nivel.
    cave_tabs = new QTabWidget();
    connect(cave_tabs, &QTabWidget::currentChanged, this, &EditorWindow::update_size_fields);
    tabs->addTab(cave_tabs, "Caverna");

    rebuild_cave_tabs(0);
    update_size_fields();
}

void EditorWindow::rebuild_cave_tabs(int selected) {
    {
        const QSignalBlocker blocker(cave_tabs);

        while (cave_tabs->count() > 0) {
            QWidget* page = cave_tabs->widget(0);
            cave_tabs->removeTab(0);
            delete page;
        }
        for (size_t i = 0; i < map.cave.size(); ++i) {
            cave_tabs->addTab(make_view(map.cave[i]), QString("Nivel %1").arg(i + 1));
        }
        cave_tabs->setCurrentIndex(selected);
    }
    update_size_fields();
}

ZoneView* EditorWindow::current_view() const {
    if (auto* view = qobject_cast<ZoneView*>(tabs->currentWidget())) {
        return view;  // granja o pueblo
    }
    if (cave_tabs != nullptr) {
        return qobject_cast<ZoneView*>(cave_tabs->currentWidget());  // nivel de la caverna
    }
    return nullptr;
}

void EditorWindow::update_size_fields() {
    ZoneView* view = current_view();
    if (view == nullptr || width_spin == nullptr) {
        return;
    }
    width_spin->setValue(view->get_zone().get_width());
    height_spin->setValue(view->get_zone().get_height());
}

void EditorWindow::on_resize_zone() {
    ZoneView* view = current_view();
    if (view == nullptr) {
        return;
    }
    try {
        view->get_zone().resize(static_cast<uint16_t>(width_spin->value()),
                                static_cast<uint16_t>(height_spin->value()));
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "No se puede cambiar el tamaño", e.what());
        update_size_fields();
        return;
    }
    view->refresh();
    set_dirty(true);
}

void EditorWindow::on_fill_zone() {
    ZoneView* view = current_view();
    if (view == nullptr) {
        return;
    }
    const auto answer = QMessageBox::question(
            this, "Rellenar zona",
            "¿Pintar toda la zona con el suelo elegido? Los objetos no se tocan.");
    if (answer != QMessageBox::Yes) {
        return;
    }
    view->get_zone().fill(ground_brush);
    view->refresh();
    set_dirty(true);
}

void EditorWindow::update_validation() {
    if (validation_list == nullptr) {
        return;
    }
    validation_list->clear();
    int errors = 0;
    for (const ValidationCheck& check: check_map(map)) {
        auto* item = new QListWidgetItem(validation_list);
        if (check.ok()) {
            item->setText("✓  " + QString::fromStdString(check.label));
            item->setForeground(QColor(90, 180, 90));
        } else {
            item->setText("✗  " + QString::fromStdString(check.label));
            item->setForeground(QColor(230, 90, 90));
            item->setToolTip(QString::fromStdString(check.error));
            ++errors;
        }
    }
    validation_summary->setText(errors == 0 ? "Listo para guardar" :
                                              QString("%1 errores").arg(errors));
}

// Estado de cambios sin guardar

void EditorWindow::set_dirty(bool value) {
    dirty = value;
    const QString name = map.name.empty() ? "Sin nombre" : QString::fromStdString(map.name);
    setWindowTitle(name + (dirty ? "*" : "") + " — Editor de mapas");
    update_validation();
}

// Archivo

bool EditorWindow::confirm_discard() {
    if (!dirty) {
        return true;
    }
    return QMessageBox::question(this, "Cambios sin guardar",
                                 "Hay cambios sin guardar. ¿Descartarlos?") == QMessageBox::Yes;
}

bool EditorWindow::confirm_save_with_errors(const std::vector<std::string>& errors) {
    QString list;
    for (const std::string& error: errors) {
        list += "• " + QString::fromStdString(error) + "\n";
    }

    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle("No se puede guardar el mundo");
    box.setText(QString("El mundo tiene %1 errores de validación.").arg(errors.size()));
    box.setInformativeText(list);
    box.addButton("Volver a editar", QMessageBox::RejectRole);
    const QPushButton* draft =
            box.addButton("Guardar igual como borrador", QMessageBox::AcceptRole);
    box.exec();
    return box.clickedButton() == draft;
}

bool EditorWindow::save_to(const QString& path) {
    const std::vector<std::string> errors = validate(map);
    if (!errors.empty() && !confirm_save_with_errors(errors)) {
        return false;
    }
    try {
        save_map(map, path.toStdString());
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Error al guardar", e.what());
        return false;
    }
    current_path = path;
    set_dirty(false);
    return true;
}

void EditorWindow::on_new() {
    if (!confirm_discard()) {
        return;
    }
    map = new_map();
    current_path.clear();
    {
        const QSignalBlocker blocker(name_edit);
        name_edit->clear();
    }
    rebuild_tabs();
    set_dirty(false);
}

void EditorWindow::on_open() {
    if (!confirm_discard()) {
        return;
    }
    const QString path =
            QFileDialog::getOpenFileName(this, "Abrir mapa", QDir::homePath(), MAP_FILTER);
    if (path.isEmpty()) {
        return;  // el usuario canceló
    }
    try {
        map = load_map(path.toStdString());
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Error al abrir", e.what());
        return;
    }
    // Mapas de antes de fijar los 10 niveles: se completan con niveles vacíos.
    // TODO: se podria sacar y descarto mapas viejos, pero por ahora los acepto. El usuario puede
    // borrar niveles si quiere.
    const bool completed = map.cave.size() < CAVE_LEVELS;
    while (map.cave.size() < CAVE_LEVELS) {
        map.cave.push_back(Zone(ZoneKind::CAVE, ZONE_WIDTH, ZONE_HEIGHT));
    }
    current_path = path;
    {
        const QSignalBlocker blocker(name_edit);
        name_edit->setText(QString::fromStdString(map.name));
    }
    rebuild_tabs();
    set_dirty(completed);  // si se agregaron niveles, hay cambios sin guardar
}

void EditorWindow::on_save() {
    if (current_path.isEmpty()) {
        on_save_as();
    } else {
        save_to(current_path);
    }
}

void EditorWindow::on_save_as() {
    const QString suggested = QDir::homePath() + "/" +
                              (map.name.empty() ? "mapa" : QString::fromStdString(map.name)) +
                              ".json";
    QString path = QFileDialog::getSaveFileName(this, "Guardar mapa", suggested, MAP_FILTER);
    if (path.isEmpty()) {
        return;
    }
    if (!path.endsWith(".json")) {
        path += ".json";
    }
    save_to(path);
}

// Cierre

void EditorWindow::closeEvent(QCloseEvent* event) {
    if (confirm_discard()) {
        event->accept();
    } else {
        event->ignore();
    }
}
