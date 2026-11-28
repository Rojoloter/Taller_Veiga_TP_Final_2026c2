#ifndef EDITOR_WINDOW_H
#define EDITOR_WINDOW_H

#include <QCloseEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QSpinBox>
#include <QString>
#include <QTabWidget>
#include <string>
#include <vector>

#include "../common/map/map.h"

#include "zone_view.h"

// Ventana principal del editor
class EditorWindow: public QMainWindow {
    Q_OBJECT
    Map map;
    GroundType ground_brush = GroundType::GRASS;
    QString current_path;  // archivo del mapa; vacío si todavía no se guardó
    bool dirty = false;    // hay cambios sin guardar
    QTabWidget* tabs;
    QTabWidget* cave_tabs;
    QLineEdit* name_edit;
    QSpinBox* width_spin = nullptr;
    QSpinBox* height_spin = nullptr;
    QLabel* validation_summary = nullptr;
    QListWidget* validation_list = nullptr;

    // Mapa vacío para "Nuevo".
    static Map new_map();

    void build_palette();
    void build_world_panel();
    void build_menu();
    // Vuelve a crear las pestañas a partir de `map` (al abrir o crear un mapa).
    void rebuild_tabs();
    // Vuelve a crear las sub-pestañas de la caverna y selecciona `selected`.
    void rebuild_cave_tabs(int selected);
    // Crea la vista de una zona, conectada para marcar cambios sin guardar.
    ZoneView* make_view(Zone& zone);

    void set_dirty(bool value);
    // Si hay cambios sin guardar, pregunta si descartarlos.
    bool confirm_discard();
    // Muestra los errores de validación.
    bool confirm_save_with_errors(const std::vector<std::string>& errors);
    // Guarda el mapa en path
    bool save_to(const QString& path);

    void on_new();
    void on_open();
    void on_save();
    void on_save_as();

    // La vista de la pestaña que se está viendo (granja, pueblo o nivel de caverna).
    ZoneView* current_view() const;
    // Muestra en los campos de tamaño el de la zona actual.
    void update_size_fields();
    void on_resize_zone();
    void on_fill_zone();

    // Vuelve a revisar el mapa y actualiza la checklist del panel "Mundo".
    void update_validation();

public:
    explicit EditorWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;
};

#endif
