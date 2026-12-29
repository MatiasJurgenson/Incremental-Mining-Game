#pragma once

#include <vector>
#include <glm/glm.hpp>
#include "inventory.hpp"

class UpgradeMenu {
public:
    UpgradeMenu();
    void update(float mouse_x, float mouse_y, glm::vec2 viewport_size, unsigned int block_size, Inventory& inventory);
    int get_sixth_sense_lvl() const { return sixth_sense_lvl; }
    int get_mining_speed() const { return mining_speed; }
    int get_stamina() const { return stamina; }
    int get_pickaxe_level() const { return pickaxe_level; }
    std::vector<glm::vec2> get_upgrade_requirements() const { return upgrade_requirements; }
    const std::vector<float>& get_upgrade_statuses() const { return upgrade_statuses; }
private:
    int sixth_sense_lvl;
    int mining_speed;
    int stamina;
    int pickaxe_level;
    std::vector<glm::vec2> upgrade_requirements;
    std::vector<float> upgrade_statuses;
};