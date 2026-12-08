#include "upgrades.hpp"
#include <iostream>
#include "shader_utils.hpp"

UpgradeMenu::UpgradeMenu()
    : sixth_sense_lvl(0),
      mining_speed(1),
      stamina(100),
      upgrade_statuses{0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f} {}

void UpgradeMenu::update(float mouse_x, float mouse_y, glm::vec2 viewport_size, unsigned int block_size) {
    // Update the upgrade menu based on mouse input
    int regular_buffer = 100;

    int buffer_x = (viewport_size.x - 3 * block_size - regular_buffer * 2) / 2;
    int buffer_y = (viewport_size.y - 3 * block_size - regular_buffer * 2) / 2;

    glm::vec2 positions[3][3];

    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            // Adjust the position to account for the buffer
            positions[i][j] = glm::vec2(buffer_x + regular_buffer * j + j * block_size, buffer_y + regular_buffer * i + i * block_size);    
        }
    }

    // mining speed upgrades are in the first row (indices 0, 1, 2)
    if (upgrade_statuses[0] == 0.5f || upgrade_statuses[1] == 0.5f || upgrade_statuses[2] == 0.5f) {
        int locked_id = -1;
        for (int i = 0; i < 3; ++i) {
            if (upgrade_statuses[i] == 0.5f) {
                locked_id = i;
                break;
            }
        }
        // Check if the mouse is over the mining speed upgrade
        if (mouse_x >= positions[0][locked_id].x && mouse_x <= positions[0][locked_id].x + block_size &&
            mouse_y >= positions[0][locked_id].y && mouse_y <= positions[0][locked_id].y + block_size) {
            mining_speed *= 2; // Double the mining speed
            upgrade_statuses[locked_id] = 1.0f; // Mark as purchased
            if (locked_id + 1 < 3) {
                upgrade_statuses[locked_id + 1] = 0.5f; // Unlock the next mining speed upgrade
            }
            std::cout << "Mining Speed Upgrade Purchased! current speed: " << mining_speed << std::endl;
        }
    }

    // stamina upgrades are in the second row (indices 3, 4, 5)
    if (upgrade_statuses[3] == 0.5f || upgrade_statuses[4] == 0.5f || upgrade_statuses[5] == 0.5f) {
        int locked_id = -1;
        for (int i = 3; i < 6; ++i) {
            if (upgrade_statuses[i] == 0.5f) {
                locked_id = i;
                break;
            }
        }
        // Check if the mouse is over the stamina upgrade
        if (mouse_x >= positions[1][locked_id - 3].x && mouse_x <= positions[1][locked_id - 3].x + block_size &&
            mouse_y >= positions[1][locked_id - 3].y && mouse_y <= positions[1][locked_id - 3].y + block_size) {
            stamina *= 2; // Double the stamina
            upgrade_statuses[locked_id] = 1.0f; // Mark as purchased
            if (locked_id + 1 < 6) {
                upgrade_statuses[locked_id + 1] = 0.5f; // Unlock the next stamina upgrade
            }
            std::cout << "Stamina Upgrade Purchased! current stamina: " << stamina << std::endl;
        }
    }

    // sixth sense upgrades are in the last row (indices 6, 7, 8)
    if (upgrade_statuses[6] == 0.5f || upgrade_statuses[7] == 0.5f || upgrade_statuses[8] == 0.5f) {
        int locked_id = -1;
        for (int i = 6; i < 9; ++i) {
            if (upgrade_statuses[i] == 0.5f) {
                locked_id = i;
                break;
            }
        }

        // Check if the mouse is over the sixth sense upgrade
        if (mouse_x >= positions[2][locked_id - 6].x && mouse_x <= positions[2][locked_id - 6].x + block_size &&
            mouse_y >= positions[2][locked_id - 6].y && mouse_y <= positions[2][locked_id - 6].y + block_size) {
            sixth_sense_lvl++;
            upgrade_statuses[locked_id] = 1.0f; // Mark as purchased
            if (locked_id + 1 < 9) {
                upgrade_statuses[locked_id + 1] = 0.5f; // Unlock the next sixth sense upgrade
            }
            if (locked_id == 6) {
                upgrade_statuses[0] = 0.5f; // Unlock the mining speed upgrade
                upgrade_statuses[3] = 0.5f; // Unlock the stamina upgrade
            }
            std::cout << "Sixth Sense Upgrade Purchased! Level: " << sixth_sense_lvl << std::endl;
        }
    }

    std::cout << "Upgrade statuses: ";
    for (const auto& status : upgrade_statuses) {
        std::cout << status << " ";
    }
    std::cout << std::endl;
}