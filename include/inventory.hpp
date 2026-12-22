#pragma once

#include <vector>

class Inventory {
public:
    Inventory();
    void update(int ore_type, int count);
    void unlock(int ore_type);
    const std::vector<int>& get_ore_counts() const { return ore_counts; }
    const std::vector<bool>& get_unlocked() const { return unlocked; }
private:
    std::vector<int> ore_counts;
    std::vector<bool> unlocked;
};