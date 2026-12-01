#ifndef COMBAT_PROGRESS_H
#define COMBAT_PROGRESS_H

#include <map>
#include <set>

#include "../../persistance/combat_progress_save_data.h"

class CombatProgress {
    int last_skeleton_room = 0;
    int consecutive_skeleton_rooms = 0;
    std::map<int, std::set<int>> defeated_vampires;
    std::map<int, std::set<int>> defeated_orcs;

    bool skeletons_completed = false;
    bool vampires_completed = false;
    bool orcs_completed = false;
    bool skull_completed = false;
    bool room_has_skull = false;
    bool received_enemy_damage = false;

public:
    CombatProgress() = default;

    // Reconstruye el progreso desde su estado guardado
    explicit CombatProgress(const CombatProgressSaveData& data);

    // Registra un esqueleto derrotado en una habitación
    void register_skeleton_defeat(int room);

    // Registra un vampiro derrotado, identificado dentro de su pareja
    void register_vampire_defeat(int pair_id, int vampire_id);

    // Registra un orco derrotado, identificado dentro de su grupo
    void register_orc_defeat(int group_id, int orc_id);

    // Inicia el seguimiento de una visita a una sala
    void enter_room(bool has_skull);

    // Registra daño recibido de cualquier enemigo durante la visita a una sala de la cueva
    void register_enemy_damage();

    // Finaliza la visita a una sala de la cueva
    void leave_room(bool survived);

    // Da por cumplidas las cuatro partes (para el cheat de completar sets)
    void complete();

    // Reinicia la secuencia de esqueletos derrotados, por ejemplo al abandonar la mina
    void reset_skeleton_sequence();

    bool has_completed_skeletons() const;
    bool has_completed_vampires() const;
    bool has_completed_orcs() const;
    bool has_completed_skull() const;

    // Devuelve el estado necesario para guardar el progreso de combate
    CombatProgressSaveData get_save_data() const;
};

#endif
