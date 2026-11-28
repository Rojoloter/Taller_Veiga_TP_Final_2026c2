#ifndef COMBAT_PROGRESS_SAVE_DATA_H
#define COMBAT_PROGRESS_SAVE_DATA_H

#include <map>
#include <set>

struct CombatProgressSaveData {
    int last_skeleton_room;
    int consecutive_skeleton_rooms;
    std::map<int, std::set<int>> defeated_vampires;
    std::map<int, std::set<int>> defeated_orcs;

    bool skeletons_completed;
    bool vampires_completed;
    bool orcs_completed;
    bool skull_completed;
    bool room_has_skull;
    bool received_enemy_damage;
};

#endif
