#include "orc_group.h"

#include "../../server_error.h"

OrcGroup::OrcGroup(const int group_id, const EnemyStats& stats,
                   const std::vector<WorldPosition>& positions):
        group_id(group_id) {
    if (group_id < 0) {
        throw InvalidGroupIDError();
    }
    if (positions.size() < MIN_ORCS || positions.size() > MAX_ORCS) {
        throw InvalidQuantityError();
    }
    for (const WorldPosition position: positions) {
        orcs.emplace_back(stats, position);
    }
}

int OrcGroup::get_id() const { return group_id; }

int OrcGroup::get_size() const { return static_cast<int>(orcs.size()); }

Orc& OrcGroup::get_orc(const int index) {
    if (index < 0 || index >= get_size()) {
        throw InvalidIndexError();
    }
    return orcs[index];
}

const Orc& OrcGroup::get_orc(const int index) const {
    if (index < 0 || index >= get_size()) {
        throw InvalidIndexError();
    }
    return orcs[index];
}
