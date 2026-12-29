#include "upgrades.hpp"
#include "shader_utils.hpp"
#include "inventory.hpp"
Inventory::Inventory() : ore_counts(5, 99), unlocked(5, false) {} // 5 ore types initialized to 0

void Inventory::unlock(int ore_type) {
        unlocked[ore_type] = true;
}

void Inventory::update(int ore_type, int count) {
    // Ensure ore_type is within bounds
    if (ore_type >= 0 && ore_type < static_cast<int>(ore_counts.size())) {
        ore_counts[ore_type] += count;

        if (!unlocked[ore_type]) {
            unlock(ore_type);
        }
    }
}