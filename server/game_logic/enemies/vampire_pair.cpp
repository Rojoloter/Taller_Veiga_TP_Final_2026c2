#include "vampire_pair.h"

#include "../../server_error.h"

VampirePair::VampirePair(const double base_speed, const int damage_hp, const int total_hp,
                         WorldPosition woman_position, WorldPosition man_position):
        woman(VampireType::WOMAN, base_speed, damage_hp, total_hp, woman_position),
        man(VampireType::MAN, base_speed, damage_hp, total_hp, man_position) {}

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

int VampirePair::attack(const VampireType type) {
    if (type == VampireType::MAN) {
        return man.attack();
    }
    if (type == VampireType::WOMAN) {
        return woman.attack();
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

void VampirePair::notify_blood(const VampireType type) {
    if (type == VampireType::MAN) {
        man.notify_blood();
    } else if (type == VampireType::WOMAN) {
        woman.notify_blood();
    } else {
        throw InvalidVampireTypeError();
    }
}

void VampirePair::add_time(const int time) {
    woman.add_time(time);
    man.add_time(time);
}

EnemyLoot VampirePair::generate_loot(const VampireType type, std::mt19937& generator) const {
    if (type == VampireType::MAN) {
        return man.generate_loot(generator);
    }
    if (type == VampireType::WOMAN) {
        return woman.generate_loot(generator);
    }
    throw InvalidVampireTypeError();
}
