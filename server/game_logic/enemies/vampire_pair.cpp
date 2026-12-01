#include "vampire_pair.h"

#include "../../server_error.h"

VampirePair::VampirePair(const int pair_id, const EnemyStats& stats,
                         const WorldPosition woman_position, const WorldPosition man_position):
        pair_id(pair_id),
        woman(stats, VampireType::WOMAN, woman_position),
        man(stats, VampireType::MAN, man_position) {
    if (pair_id < 0) {
        throw InvalidGroupIDError();
    }
}

void VampirePair::receive_damage(const VampireType target, const int damage) {
    switch (target) {
        case VampireType::MAN: {
            const bool was_alive = man.get_current_hp() > 0;
            man.receive_damage(damage);
            if (was_alive && man.get_current_hp() <= 0 && woman.get_current_hp() > 0) {
                woman.enter_frenzy();
            }
            break;
        }
        case VampireType::WOMAN: {
            const bool was_alive = woman.get_current_hp() > 0;
            woman.receive_damage(damage);
            if (was_alive && woman.get_current_hp() <= 0 && man.get_current_hp() > 0) {
                man.enter_frenzy();
            }
            break;
        }
        default: {
            throw InvalidVampireTypeError();
        }
    }
}

int VampirePair::attack(const VampireType type, const WorldPosition target) {
    if (type == VampireType::MAN) {
        return man.attack(target);
    }
    if (type == VampireType::WOMAN) {
        return woman.attack(target);
    }
    throw InvalidVampireTypeError();
}

int VampirePair::get_current_hp(const VampireType type) const {
    if (type == VampireType::MAN) {
        return man.get_current_hp();
    }
    if (type == VampireType::WOMAN) {
        return woman.get_current_hp();
    }
    throw InvalidVampireTypeError();
}

double VampirePair::get_speed(const VampireType type) const {
    if (type == VampireType::MAN) {
        return man.get_speed();
    }
    if (type == VampireType::WOMAN) {
        return woman.get_speed();
    }
    throw InvalidVampireTypeError();
}

void VampirePair::notify_blood(const WorldPosition blood_position) {
    woman.notify_blood(blood_position);
    man.notify_blood(blood_position);
}

void VampirePair::add_time(const int time) {
    woman.add_time(time);
    man.add_time(time);
}

std::optional<EnemyLoot> VampirePair::drop_loot(const VampireType type, std::mt19937& generator) {
    if (type == VampireType::MAN) {
        return man.drop_loot(generator);
    }
    if (type == VampireType::WOMAN) {
        return woman.drop_loot(generator);
    }
    throw InvalidVampireTypeError();
}

Vampire& VampirePair::get_vampire(const VampireType type) {
    if (type == VampireType::MAN) {
        return man;
    }
    if (type == VampireType::WOMAN) {
        return woman;
    }
    throw InvalidVampireTypeError();
}

int VampirePair::get_id() const { return pair_id; }

const Vampire& VampirePair::get_vampire(const VampireType type) const {
    if (type == VampireType::MAN) {
        return man;
    }
    if (type == VampireType::WOMAN) {
        return woman;
    }
    throw InvalidVampireTypeError();
}
