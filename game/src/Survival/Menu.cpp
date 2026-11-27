#include "Survival/Menu.h"
#include "Survival/World.h"
#include <imgui.h>

namespace Survival {

Menu::Menu(Game* game)
    : m_game(game)
{
    refreshSlots();
}

void Menu::refreshSlots() {
    m_slots = World::listSaveSlots(World::defaultSavesRoot());
}

MenuAction Menu::update() {
    if (!m_visible || !m_game)
        return MenuAction::None;

    MenuAction action = MenuAction::None;

    const ImGuiIO& io = ImGui::GetIO();
    const ImVec2 center(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);

    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(320.f, m_showLoad ? 360.f : 220.f), ImGuiCond_Always);
    ImGui::Begin("Digjim Survival", nullptr,
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove);

    ImGui::TextUnformatted("Open World");
    ImGui::Separator();

    if (!m_showLoad) {
        if (ImGui::Button("Play", ImVec2(-1.f, 40.f))) {
            m_selectedSlot.clear();
            action = MenuAction::Play;
        }
        if (ImGui::Button("Load", ImVec2(-1.f, 40.f))) {
            refreshSlots();
            m_showLoad = true;
        }
        if (ImGui::Button("Exit", ImVec2(-1.f, 40.f))) {
            action = MenuAction::Exit;
        }
    }
    else {
        ImGui::TextUnformatted("Select a save:");
        ImGui::BeginChild("slots", ImVec2(0.f, 220.f), true);
        if (m_slots.empty()) {
            ImGui::TextDisabled("(no saves yet)");
        }
        else {
            for (const auto& slot : m_slots) {
                if (ImGui::Selectable(slot.c_str())) {
                    m_selectedSlot = slot;
                    action = MenuAction::Load;
                    m_showLoad = false;
                }
            }
        }
        ImGui::EndChild();
        if (ImGui::Button("Back", ImVec2(-1.f, 32.f)))
            m_showLoad = false;
    }

    ImGui::End();
    return action;
}

} // namespace Survival
