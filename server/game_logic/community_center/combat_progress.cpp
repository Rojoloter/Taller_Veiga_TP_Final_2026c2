#include "combat_progress.h"

#include "../../server_error.h"

void CombatProgress::register_skeleton_defeat(const int room) {
    if (room < 1) {
        throw InvalidIndexError();
    }
    if (skeletons_completed || room == last_skeleton_room) {
        return;
    }
    if (room == last_skeleton_room + 1) {
        consecutive_skeleton_rooms++;
    } else {
        consecutive_skeleton_rooms = 1;
    }
    last_skeleton_room = room;
    if (consecutive_skeleton_rooms >= 3) {
        skeletons_completed = true;
    }
}

void CombatProgress::register_vampire_defeat(const int pair_id, const int vampire_id) {
    if (pair_id < 0 || vampire_id < 0) {
        throw InvalidIndexError();
    }
    defeated_vampires[pair_id].insert(vampire_id);
    if (defeated_vampires[pair_id].size() >= 2) {
        vampires_completed = true;
    }
}

void CombatProgress::register_orc_defeat(const int group_id, const int orc_id) {
    if (group_id < 0 || orc_id < 0) {
        throw InvalidIndexError();
    }
    defeated_orcs[group_id].insert(orc_id);
    if (defeated_orcs[group_id].size() >= 4) {
        orcs_completed = true;
    }
}

void CombatProgress::enter_room(const bool has_skull) {
    room_has_skull = has_skull;
    received_enemy_damage = false;
}

void CombatProgress::register_enemy_damage() { received_enemy_damage = true; }

void CombatProgress::leave_room(const bool survived) {
    if (room_has_skull && survived && !received_enemy_damage) {
        skull_completed = true;
    }
    room_has_skull = false;
    received_enemy_damage = false;
}

bool CombatProgress::has_completed_skeletons() const { return skeletons_completed; }

bool CombatProgress::has_completed_vampires() const { return vampires_completed; }

bool CombatProgress::has_completed_orcs() const { return orcs_completed; }

bool CombatProgress::has_completed_skull() const { return skull_completed; }

void CombatProgress::reset_skeleton_sequence() {
    last_skeleton_room = 0;
    consecutive_skeleton_rooms = 0;
}

void CombatProgress::complete() {
    skeletons_completed = true;
    vampires_completed = true;
    orcs_completed = true;
    skull_completed = true;
}
