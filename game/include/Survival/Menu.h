#pragma once

#include "Game/Game.h"
#include <string>
#include <vector>

namespace Survival {

enum class MenuAction {
    None,
    Play,
    Load,
    Exit
};

/**
 * @brief Simple ImGui main menu for Digjim Survival (Play / Load / Exit).
 */
class Menu {
public:
    explicit Menu(Game* game);

    void setVisible(bool visible) { m_visible = visible; }
    bool visible() const { return m_visible; }

    /// @brief Draw and poll; returns a one-shot action when a button is pressed.
    MenuAction update();

    /// @brief Slot folder name chosen by Load (empty if Play).
    const std::string& selectedSlot() const { return m_selectedSlot; }

    void refreshSlots();

private:
    Game* m_game = nullptr;
    bool m_visible = true;
    bool m_showLoad = false;
    std::vector<std::string> m_slots;
    std::string m_selectedSlot;
};

} // namespace Survival
