#ifndef COMBAT_PROGRESS_H
#define COMBAT_PROGRESS_H

#include <map>
#include <set>

class CombatProgress {
    int last_skeleton_room = 0;
    int consecutive_skeleton_rooms = 0;
    std::map<int, std::set<int>> defeated_vampires;
    std::map<int, std::set<int>> defeated_orcs;

    bool skeletons_completed = false;
    bool vampires_completed = false;
    bool orcs_completed = false;
    bool skull_completed = false;

public:
    //Registra un esqueleto derrotado en una habitación
    void register_skeleton_defeat(int room);

    //Registra un vampiro derrotado, identificado dentro de su pareja
    void register_vampire_defeat(int pair_id, int vampire_id);

    //Registra un orco derrotado, identificado dentro de su grupo
    void register_orc_defeat(int group_id, int orc_id);

    //Registra haber sobrevivido a una sala con calavera sin recibir daño
    void register_skull_survival();

    //Reinicia la secuencia de esqueletos derrotados, por ejemplo al abandonar la mina
    void reset_skeleton_sequence();

    bool has_completed_skeletons() const;
    bool has_completed_vampires() const;
    bool has_completed_orcs() const;
    bool has_completed_skull() const;
};

#endif
