#ifndef ORC_GROUP_H
#define ORC_GROUP_H

#include <vector>

#include "orc.h"

class OrcGroup {
    static constexpr int MIN_ORCS = 3;
    static constexpr int MAX_ORCS = 6;

    int group_id;
    std::vector<Orc> orcs;

public:
    OrcGroup(int group_id, const EnemyStats& stats, const std::vector<WorldPosition>& positions);

    // Devuelve el ID del grupo de orcos
    int get_id() const;

    // Devuelve la cantidad de orcos en el grupo
    int get_size() const;

    // Devuelve un orco del grupo
    Orc& get_orc(int index);
    const Orc& get_orc(int index) const;

    // Deshabilita copia
    OrcGroup(const OrcGroup&) = delete;
    OrcGroup& operator=(const OrcGroup&) = delete;

    // Habilita movimiento
    OrcGroup(OrcGroup&&) noexcept = default;
    OrcGroup& operator=(OrcGroup&&) noexcept = default;
};

#endif
