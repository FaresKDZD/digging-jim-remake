#include "HUD/Toolbar.h"
#include "Editor/Editor.h"
#include "Cave/Entity/Entity.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <filesystem>
#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif
#include "tinyfiledialogs.h"

static void openUrl(const char* path)
{
    std::string absPath = std::filesystem::absolute(path).string();
#ifdef _WIN32
    ShellExecuteA(nullptr, "open", absPath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#elif defined(__APPLE__)
    std::string cmd = "open \"" + absPath + "\"";
    if (std::system(cmd.c_str())) {}
#else
    // Detect WSL and open via Windows explorer instead of xdg-open
    bool isWSL = false;
    {
        std::ifstream ver("/proc/sys/kernel/osrelease");
        std::string line;
        if (std::getline(ver, line))
        {
            std::string low = line;
            std::transform(low.begin(), low.end(), low.begin(), ::tolower);
            isWSL = low.find("microsoft") != std::string::npos;
        }
    }
    if (isWSL)
    {
        FILE* pipe = popen(("wslpath -w '" + absPath + "'").c_str(), "r");
        if (pipe)
        {
            char buf[4096] = {};
            if (fgets(buf, sizeof(buf), pipe))
            {
                std::string winPath(buf);
                if (!winPath.empty() && winPath.back() == '\n') winPath.pop_back();
                std::system(("explorer.exe \"" + winPath + "\"").c_str());
            }
            pclose(pipe);
        }
    }
    else
    {
        if (std::system(("xdg-open \"" + absPath + "\"").c_str())) {}
    }
#endif
}

static bool customEditorPopupOpen()
{
    return ImGui::IsPopupOpen("##well_props")
        || ImGui::IsPopupOpen("##portal_props")
        || ImGui::IsPopupOpen("##genom_props")
        || ImGui::IsPopupOpen("##fish_props")
        || ImGui::IsPopupOpen("##tools_ctx")
        || ImGui::IsPopupOpen("##caves_list_ctx");
}

static ImGuiHoveredFlags menuBarHoverFlags()
{
    return customEditorPopupOpen()
        ? ImGuiHoveredFlags_None
        : ImGuiHoveredFlags_AllowWhenBlockedByPopup;
}

HUD::Editor::Toolbar::Toolbar(::Editor* editor) : m_editor(editor)
{
    std::ifstream f("./assets/builder.txt");
    if (f)
    {
        std::ostringstream ss;
        ss << f.rdbuf();
        m_aboutText = ss.str();
    }
}

void HUD::Editor::Toolbar::draw(HUD::Editor::Panel* editorPanel, bool developerMode)
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.f, 4.f));

    if (!ImGui::BeginMainMenuBar()) { ImGui::PopStyleVar(); return; }

    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, m_clrBg);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive,  m_clrBg);

    drawFileMenu();
    drawEditMenu();
    drawViewMenu();
    drawToolsMenu(editorPanel);
    drawHelpMenu();

    if (developerMode)
        ImGui::TextUnformatted("(Developer Mode)");

    ImGui::PopStyleColor(2);
    ImGui::EndMainMenuBar();
    ImGui::PopStyleVar();

    drawAboutPopup();
}

void HUD::Editor::Toolbar::drawMenuBorder(ImVec2 r0, ImVec2 r1, bool pressed)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 light = IM_COL32(255, 255, 255, 255);
    const ImU32 dark  = IM_COL32(128, 128, 128, 255);
    const ImU32 tl = pressed ? dark : light;
    const ImU32 br = pressed ? light : dark;
    dl->AddLine(r0,                    {r1.x - 1, r0.y},     tl);
    dl->AddLine(r0,                    {r0.x,     r1.y - 1}, tl);
    dl->AddLine({r0.x,     r1.y - 1}, {r1.x,     r1.y - 1}, br);
    dl->AddLine({r1.x - 1, r0.y},     {r1.x - 1, r1.y},     br);
}

void HUD::Editor::Toolbar::drawFileMenu()
{
    bool open = ImGui::BeginMenu("File");
    bool hov  = ImGui::IsItemHovered(menuBarHoverFlags());
    ImVec2 r0 = ImGui::GetItemRectMin(), r1 = ImGui::GetItemRectMax();
    if (open)
    {
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, m_clrNavy);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive,  m_clrNavy);
        ImGui::Indent(m_menuIndent);
        if (ImGui::MenuItem("New", "Ctrl+N")) m_editor->actionNewFile();
        if (ImGui::MenuItem("Open...",    "Ctrl+O")) m_editor->actionOpenFile();
        if (ImGui::MenuItem("Save",       "Ctrl+S")) m_editor->actionSaveFile();
        if (ImGui::MenuItem("Save As...", "Ctrl+A")) m_editor->actionSaveFileAs();
        ImGui::Separator();
        if (ImGui::MenuItem("Settings..."))          m_editor->actionShowSettings();
        ImGui::Separator();
        if (ImGui::MenuItem("Test Level", "Ctrl+T")) m_editor->actionTest();
        if (ImGui::MenuItem("Simulate", nullptr, m_editor->isSimulating())) m_editor->actionSimulate();
        ImGui::Separator();
        if (ImGui::MenuItem("Exit"))                 m_editor->actionExit();
        ImGui::Unindent(m_menuIndent);
        ImGui::PopStyleColor(2);
        ImGui::EndMenu();
    }
    if (hov || open) drawMenuBorder(r0, r1, open);
}

void HUD::Editor::Toolbar::drawEditMenu()
{
    bool open = ImGui::BeginMenu("Edit");
    bool hov  = ImGui::IsItemHovered(menuBarHoverFlags());
    ImVec2 r0 = ImGui::GetItemRectMin(), r1 = ImGui::GetItemRectMax();
    if (open)
    {
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, m_clrNavy);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive,  m_clrNavy);
        ImGui::Indent(m_menuIndent);
        if (ImGui::MenuItem("Undo", "Ctrl+Z", false, m_editor->canUndo())) m_editor->actionUndo();
        if (ImGui::MenuItem("Redo", "Ctrl+Y", false, m_editor->canRedo())) m_editor->actionRedo();
        ImGui::Separator();
        if (ImGui::MenuItem("Copy",  "Ctrl+C")) m_editor->actionCopySelection();
        if (ImGui::MenuItem("Paste", "Ctrl+V")) m_editor->actionPasteSelection();
        ImGui::Separator();
        if (ImGui::MenuItem("Copy Level",  "Ctrl+Shift+C")) m_editor->actionCopyLevel();
        if (ImGui::MenuItem("Paste Level", "Ctrl+Shift+V")) m_editor->actionPasteLevel();
        if (ImGui::MenuItem("Clear Level", "Ctrl+L")) m_editor->actionClearLevel();
        ImGui::Separator();
        if (ImGui::MenuItem("Insert Level", "Insert")) m_editor->actionInsertLevel();
        if (ImGui::MenuItem("Remove Level", "Delete")) m_editor->actionDeleteLevel();
        ImGui::Separator();
        if (ImGui::MenuItem("Cave Properties...", "Ctrl+P")) m_editor->actionShowCaveProperties();
        if (ImGui::MenuItem("Caves List")) m_editor->actionShowCavesList();
        ImGui::Separator();
        if (ImGui::MenuItem("Random Distribution", "Ctrl+R")) m_editor->actionRandomDist();
        ImGui::Unindent(m_menuIndent);
        ImGui::PopStyleColor(2);
        ImGui::EndMenu();
    }
    if (hov || open) drawMenuBorder(r0, r1, open);
}

void HUD::Editor::Toolbar::drawViewMenu()
{
    bool open = ImGui::BeginMenu("View");
    bool hov  = ImGui::IsItemHovered(menuBarHoverFlags());
    ImVec2 r0 = ImGui::GetItemRectMin(), r1 = ImGui::GetItemRectMax();
    if (open)
    {
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, m_clrNavy);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive,  m_clrNavy);
        ImGui::Indent(m_menuIndent);
        if (ImGui::MenuItem("Next Level",     "+")) m_editor->actionNextLevel();
        if (ImGui::MenuItem("Previous Level", "-")) m_editor->actionPrevLevel();
        ImGui::Separator();
        if (ImGui::MenuItem("Normal Blocks"))       m_editor->actionSetSmallBlocks(false);
        if (ImGui::MenuItem("Small Blocks"))        m_editor->actionSetSmallBlocks(true);
        ImGui::Unindent(m_menuIndent);
        ImGui::PopStyleColor(2);
        ImGui::EndMenu();
    }
    if (hov || open) drawMenuBorder(r0, r1, open);
}

void HUD::Editor::Toolbar::drawToolItems(HUD::Editor::Panel* editorPanel)
{
    Cave::Entity::Type selType = editorPanel->getSelectedType();
    auto tool = [&](const char* label, const char* shortcut,
                    int px, int py, Cave::Entity::Type type)
    {
        if (ImGui::MenuItem(label, shortcut))
            editorPanel->selectType(px, py);
        if (type == selType
            || (Cave::Entity::isPegul(type) && Cave::Entity::isPegul(selType))
            || (Cave::Entity::isFusion(type) && Cave::Entity::isFusion(selType))
            || (Cave::Entity::isPyrozoVariant(type) && Cave::Entity::isPyrozoVariant(selType))
            || (Cave::Entity::isAngelVariant(type) && Cave::Entity::isAngelVariant(selType))
            || (Cave::Entity::isSoulVariant(type) && Cave::Entity::isSoulVariant(selType))
            || (Cave::Entity::isDirtVariant(type) && Cave::Entity::isDirtVariant(selType))
            || (Cave::Entity::isJimlinSlotType(type) && Cave::Entity::isJimlinSlotType(selType))
            || (Cave::Entity::isGateVariant(type) && Cave::Entity::isGateVariant(selType))
            || (Cave::Entity::isJimlinBlockVariant(type) && Cave::Entity::isJimlinBlockVariant(selType))
            || (Cave::Entity::isJimlinShipVariant(type) && Cave::Entity::isJimlinShipVariant(selType))
            || (Cave::Entity::isMossVariant(type) && Cave::Entity::isMossVariant(selType))
            || (Cave::Entity::isSandVariant(type) && Cave::Entity::isSandVariant(selType))
            || (Cave::Entity::isSingerSlotType(type) && Cave::Entity::isSingerSlotType(selType)))
        {
            ImVec2 rmin = ImGui::GetItemRectMin();
            ImVec2 rmax = ImGui::GetItemRectMax();
            float cy = (rmin.y + rmax.y) * 0.5f;
            float cx = rmin.x - (m_menuScale > 1.f ? 9.f : 7.f);
            ImGui::GetWindowDrawList()->AddCircleFilled(
                ImVec2(cx, cy), ImGui::GetFontSize() * 0.15f, IM_COL32(0, 0, 0, 255));
        }
    };

    tool("Space",                    "1", 0, 0, Cave::Entity::Type::Space);
    tool("Dirt",                     "2", HUD::Editor::Panel::DirtSlotX, HUD::Editor::Panel::DirtSlotY, Cave::Entity::Type::Dirt);
    tool("Boulder",                  "3", 2, 0, Cave::Entity::Type::Boulder);
    tool("Diamond",                  "4", 0, 1, Cave::Entity::Type::Diamond);
    tool("Wall",                     "5", 0, 2, Cave::Entity::Type::Wall);
    tool("Solid Wall",               "6", 1, 2, Cave::Entity::Type::SolidWall);
    tool("Magic Wall",               "7", 2, 2, Cave::Entity::Type::MagicWallActive);
    tool("Protozo",                  "8", 0, 4, Cave::Entity::Type::Protozo);
    tool("Cave Gull",                "9", 1, 4, Cave::Entity::Type::CaveGull);
    tool("Amoeba",                   "0", 2, 5, Cave::Entity::Type::Amoeba);
    tool("Horizontal Tube",          "",  0, 7, Cave::Entity::Type::TubeHorizontal);
    tool("Vertical Tube",            "",  1, 7, Cave::Entity::Type::TubeVertical);
    tool("Cross Tube",               "",  2, 7, Cave::Entity::Type::TubeCross);
    tool("Tube Right",               "",  1, 8, Cave::Entity::Type::TubeRight);
    tool("Tube Left",                "",  0, 8, Cave::Entity::Type::TubeLeft);
    tool("Tube Up",                  "",  2, 8, Cave::Entity::Type::TubeUp);
    tool("Tube Down",                "",  0, 9, Cave::Entity::Type::TubeDown);
    tool("Horizontal Expanding Wall","",  0, 3, Cave::Entity::Type::HorizontalWall);
    tool("Vertical Expanding Wall",  "",  1, 3, Cave::Entity::Type::VerticalWall);
    tool("Plasma",                   "",  2, 3, Cave::Entity::Type::Plasma);
    tool("Detonator",                "",  0, 6, Cave::Entity::Type::Detonator);
    tool("TNT Box",                  "",  1, 6, Cave::Entity::Type::TNT);
    tool("Drop Bomb",                "",  2, 6, Cave::Entity::Type::Bomb);
    tool("Fragile Diamond",          "",  1, 1, Cave::Entity::Type::FragileDiamond);
    tool("Diamond Eater",            "",  2, 4, Cave::Entity::Type::Eater);
    tool("Aggressor",                "",  0, 5, Cave::Entity::Type::Aggressor);
    tool("Cilia",                    "",  1, 5, Cave::Entity::Type::Cilia);
    tool("Granite Ore",              "",  2, 1, Cave::Entity::Type::Ore);
    tool("Start Door",               "",  1, 9, Cave::Entity::Type::StartDoor);
    tool("Exit Door",                "",  2, 9, Cave::Entity::Type::ExitDoor);
    tool("Sand",                     "",  HUD::Editor::Panel::SandSlotX, HUD::Editor::Panel::SandSlotY, Cave::Entity::Type::Sand);
    tool("Shale",                    "",  HUD::Editor::Panel::ShaleSlotX, HUD::Editor::Panel::ShaleSlotY, Cave::Entity::Type::Shale);
    tool("Gravel",                   "",  2, 10, Cave::Entity::Type::Gravel);
    tool("Chum",                     "",  0, 11, Cave::Entity::Type::Chum);
    tool("Magma",                    "",  1, 11, Cave::Entity::Type::Magma);
    tool("Moss",                     "",  HUD::Editor::Panel::MossSlotX, HUD::Editor::Panel::MossSlotY, Cave::Entity::Type::Moss);
    tool("Snow",                     "",  HUD::Editor::Panel::SnowSlotX, HUD::Editor::Panel::SnowSlotY, Cave::Entity::Type::Snow);
    tool("Nebula",                   "",  HUD::Editor::Panel::NebulaSlotX, HUD::Editor::Panel::NebulaSlotY, Cave::Entity::Type::Nebula);
    tool("Water",                    "",  2, 12, Cave::Entity::Type::Water);
    tool("Elixir",                   "",  HUD::Editor::Panel::ElixirSlotX, HUD::Editor::Panel::ElixirSlotY, Cave::Entity::Type::Elixir);
    tool("Magic Boulder",            "",  1, 13, Cave::Entity::Type::MagicBoulder);
    tool("Hot Boulder",              "",  2, 13, Cave::Entity::Type::HotBoulder);
    tool("Mossy Boulder",            "",  0, 14, Cave::Entity::Type::MossyBoulder);
    tool("Snow Boulder",             "",  HUD::Editor::Panel::SnowBoulderSlotX, HUD::Editor::Panel::SnowBoulderSlotY, Cave::Entity::Type::SnowBoulder);
    tool("Hollow Diamond",           "",  2, 14, Cave::Entity::Type::HollowDiamond);
    tool("Paragon",                  "",  HUD::Editor::Panel::ParagonSlotX, HUD::Editor::Panel::ParagonSlotY, Cave::Entity::Type::Paragon);
    tool("Ruby",                     "",  1, 15, Cave::Entity::Type::Ruby);
    tool("Pyrobe",                   "",  2, 15, Cave::Entity::Type::Pyrobe);
    tool("Spinel",                   "",  0, 16, Cave::Entity::Type::Spinel);
    tool("Hourglass",                "",  1, 16, Cave::Entity::Type::Hourglass);
    tool("Emerald",                  "",  2, 16, Cave::Entity::Type::Emerald);
    tool("Lapis",                    "",  0, 17, Cave::Entity::Type::Lapis);
    tool("Time Bomb",                "",  1, 17, Cave::Entity::Type::TimeBomb);
    tool("Trap",                     "",  2, 17, Cave::Entity::Type::TrapEmpty);
    tool("Landmine",                 "",  0, 18, Cave::Entity::Type::Landmine);
    tool("Lock",                     "",  1, 18, Cave::Entity::Type::Lock);
    tool("Key",                      "",  2, 18, Cave::Entity::Type::Key);
    tool("Fan",                      "",  0, 19, Cave::Entity::Type::Fan);
    tool("Gate",                     "",  HUD::Editor::Panel::GateSlotX, HUD::Editor::Panel::GateSlotY, Cave::Entity::Type::Gate);
    tool("Jimlin Block",             "",  HUD::Editor::Panel::JimlinBlockSlotX, HUD::Editor::Panel::JimlinBlockSlotY, Cave::Entity::Type::JimlinBlock);
    tool("Jimlin Ship",              "",  HUD::Editor::Panel::JimlinShipSlotX, HUD::Editor::Panel::JimlinShipSlotY, Cave::Entity::Type::JimlinShipInactive);
    tool("Well",                     "",  1, 20, Cave::Entity::Type::Well);
    tool("Portal",                   "",  2, 20, Cave::Entity::Type::Portal);
    tool("Flipflop",                 "",  0, 21, Cave::Entity::Type::Flipflop);
    tool("Questo",                   "",  1, 21, Cave::Entity::Type::Questo);
    tool("Singer Door",              "",  HUD::Editor::Panel::SingerSlotX, HUD::Editor::Panel::SingerSlotY, Cave::Entity::Type::SingerDoor);
    tool("Obsidian Wall",            "",  0, 22, Cave::Entity::Type::ObsidianWall);
    tool("Lava",                     "",  1, 22, Cave::Entity::Type::Lava);
    tool("Buildit",                  "",  HUD::Editor::Panel::BuilditSlotX, HUD::Editor::Panel::BuilditSlotY, Cave::Entity::Type::Buildit);
    tool("Spinner",                  "",  0, 23, Cave::Entity::Type::Spinner);
    tool("Blob",                     "",  1, 23, Cave::Entity::Type::Blob);
    tool("Sludg",                    "",  2, 23, Cave::Entity::Type::Sludg);
    tool("Pegul",                    "",  HUD::Editor::Panel::PegulSlotX, HUD::Editor::Panel::PegulSlotY, Cave::Entity::Type::PegulNormo);
    tool("Boulder Eater",            "",  1, 24, Cave::Entity::Type::BoulderEater);
    tool("Pyram",                    "",  2, 24, Cave::Entity::Type::Pyram);
    tool("Gallop Queen",             "",  0, 25, Cave::Entity::Type::GallopQueen);
    tool("Gallop Egg",               "",  1, 25, Cave::Entity::Type::GallopEgg);
    tool("Gallop",                   "",  2, 25, Cave::Entity::Type::Gallop);
    tool("Creep",                    "",  0, 26, Cave::Entity::Type::Creep);
    tool("Tetrapus",                 "",  1, 26, Cave::Entity::Type::Tetrapus);
    tool("Glutton",                  "",  2, 26, Cave::Entity::Type::Glutton);
    tool("Binocule",                 "",  0, 27, Cave::Entity::Type::Binocule);
    tool("Fusion",                   "",  HUD::Editor::Panel::FusionSlotX, HUD::Editor::Panel::FusionSlotY, Cave::Entity::Type::Fusion1);
    tool("Puffer",                   "",  2, 27, Cave::Entity::Type::Puffer);
    tool("Charger",                  "",  0, 28, Cave::Entity::Type::Charger);
    tool("Pyrozo",                   "",  HUD::Editor::Panel::PyrozoSlotX, HUD::Editor::Panel::PyrozoSlotY, Cave::Entity::Type::Pyrozo);
    tool("Hellgull",                 "",  2, 28, Cave::Entity::Type::Hellgull);
    tool("Charia",                   "",  0, 29, Cave::Entity::Type::Charia);
    tool("Worm",                     "",  1, 29, Cave::Entity::Type::Worm);
    tool("Plankton",                 "",  2, 29, Cave::Entity::Type::Plankton);
    tool("Mole",                     "",  0, 30, Cave::Entity::Type::Mole);
    tool("Macow Egg",                "",  1, 30, Cave::Entity::Type::MacowEgg);
    tool("Macow",                    "",  2, 30, Cave::Entity::Type::Macow);
    tool("Jelly",                    "",  0, 31, Cave::Entity::Type::Jelly);
    tool("Caterpillar",              "",  1, 31, Cave::Entity::Type::Caterpillar);
    tool("Butterfly",                "",  2, 31, Cave::Entity::Type::Butterfly);
    tool("Mimic",                    "",  0, 32, Cave::Entity::Type::Mimic);
    tool("Shade",                    "",  1, 32, Cave::Entity::Type::Shade);
    tool("Grouper",                  "",  2, 32, Cave::Entity::Type::Grouper);
    tool("Genom",                    "",  HUD::Editor::Panel::GenomSlotX, HUD::Editor::Panel::GenomSlotY, Cave::Entity::Type::Genom);
    tool("Hive Wall",                "",  HUD::Editor::Panel::HiveWallSlotX, HUD::Editor::Panel::HiveWallSlotY, Cave::Entity::Type::HiveWall);
    tool("Hive Matriarch",           "",  HUD::Editor::Panel::HiveMatriarchSlotX, HUD::Editor::Panel::HiveMatriarchSlotY, Cave::Entity::Type::HiveMatriarch);
    tool("Compressor",               "",  0, 34, Cave::Entity::Type::Compressor);
    tool("Fish",                     "",  HUD::Editor::Panel::FishSlotX, HUD::Editor::Panel::FishSlotY, Cave::Entity::Type::Fish);
    tool("Coral",                    "",  HUD::Editor::Panel::CoralSlotX, HUD::Editor::Panel::CoralSlotY, Cave::Entity::Type::Coral);
    tool("Hydran",                   "",  HUD::Editor::Panel::HydranSlotX, HUD::Editor::Panel::HydranSlotY, Cave::Entity::Type::Hydran);
    tool("Buoya",                    "",  HUD::Editor::Panel::BuoyaSlotX, HUD::Editor::Panel::BuoyaSlotY, Cave::Entity::Type::Buoya);
    tool("Squipus",                  "",  HUD::Editor::Panel::SquipusSlotX, HUD::Editor::Panel::SquipusSlotY, Cave::Entity::Type::Squipus);
    tool("Parasite",                 "",  0, 36, Cave::Entity::Type::Parasite);
    tool("Puppeteer",                "",  HUD::Editor::Panel::PuppeteerSlotX, HUD::Editor::Panel::PuppeteerSlotY, Cave::Entity::Type::Puppeteer);
    tool("Predator",                 "",  2, 36, Cave::Entity::Type::Predator);
    tool("Patrol",                   "",  HUD::Editor::Panel::PatrolSlotX, HUD::Editor::Panel::PatrolSlotY, Cave::Entity::Type::Patrol);
    tool("Quasar",                   "",  HUD::Editor::Panel::QuasarSlotX, HUD::Editor::Panel::QuasarSlotY, Cave::Entity::Type::Quasar);
    tool("Sentinel",                 "",  HUD::Editor::Panel::SentinelSlotX, HUD::Editor::Panel::SentinelSlotY, Cave::Entity::Type::Sentinel);
    tool("Viro",                     "",  HUD::Editor::Panel::ViroSlotX, HUD::Editor::Panel::ViroSlotY, Cave::Entity::Type::Viro);
    tool("Shelled",                  "",  HUD::Editor::Panel::ShelledSlotX, HUD::Editor::Panel::ShelledSlotY, Cave::Entity::Type::Shelled);
    tool("Yeti",                     "",  HUD::Editor::Panel::YetiSlotX, HUD::Editor::Panel::YetiSlotY, Cave::Entity::Type::Yeti);
    tool("Sleeper",                  "",  HUD::Editor::Panel::SleeperSlotX, HUD::Editor::Panel::SleeperSlotY, Cave::Entity::Type::Sleeper);
    tool("Snow Storm",               "",  HUD::Editor::Panel::SnowStormSlotX, HUD::Editor::Panel::SnowStormSlotY, Cave::Entity::Type::SnowStorm);
    tool("Soul",                     "",  HUD::Editor::Panel::SoulSlotX, HUD::Editor::Panel::SoulSlotY, Cave::Entity::Type::Soul);
    tool("Radiozo",                  "",  HUD::Editor::Panel::RadiozoSlotX, HUD::Editor::Panel::RadiozoSlotY, Cave::Entity::Type::Radiozo);
    tool("Heaven Gull",              "",  HUD::Editor::Panel::HeavenGullSlotX, HUD::Editor::Panel::HeavenGullSlotY, Cave::Entity::Type::HeavenGull);
    tool("Zohal",                    "",  HUD::Editor::Panel::ZohalSlotX, HUD::Editor::Panel::ZohalSlotY, Cave::Entity::Type::Zohal);
    tool("Funnel",                   "",  HUD::Editor::Panel::FunnelSlotX, HUD::Editor::Panel::FunnelSlotY, Cave::Entity::Type::Funnel);
    tool("Molder",                   "",  HUD::Editor::Panel::MolderSlotX, HUD::Editor::Panel::MolderSlotY, Cave::Entity::Type::Molder);
    tool("Mesmer",                   "",  HUD::Editor::Panel::MesmerSlotX, HUD::Editor::Panel::MesmerSlotY, Cave::Entity::Type::Mesmer);
    tool("Agent",                    "",  HUD::Editor::Panel::AgentSlotX, HUD::Editor::Panel::AgentSlotY, Cave::Entity::Type::Agent);
    tool("Angel",                      "",  HUD::Editor::Panel::AngelSlotX, HUD::Editor::Panel::AngelSlotY, Cave::Entity::Type::Angel);
    tool("Jimlin",                   "",  HUD::Editor::Panel::JimlinSlotX, HUD::Editor::Panel::JimlinSlotY, Cave::Entity::Type::Jimlin1);
}

void HUD::Editor::Toolbar::drawToolsMenu(HUD::Editor::Panel* editorPanel)
{
    bool open = ImGui::BeginMenu("Tools");
    bool hov  = ImGui::IsItemHovered(menuBarHoverFlags());
    ImVec2 r0 = ImGui::GetItemRectMin(), r1 = ImGui::GetItemRectMax();
    if (open)
    {
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, m_clrNavy);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive,  m_clrNavy);
        ImGui::Indent(m_menuIndent);
        drawToolItems(editorPanel);
        ImGui::Unindent(m_menuIndent);
        ImGui::PopStyleColor(2);
        ImGui::EndMenu();
    }
    if (hov || open) drawMenuBorder(r0, r1, open);
}

void HUD::Editor::Toolbar::drawToolsContextPopup(HUD::Editor::Panel* editorPanel)
{
    if (ImGui::BeginPopup("##tools_ctx"))
    {
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, m_clrNavy);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive,  m_clrNavy);
        ImGui::Indent(20.f);
        drawToolItems(editorPanel);
        ImGui::Unindent(20.f);
        ImGui::PopStyleColor(2);
        ImGui::EndPopup();
    }
}

void HUD::Editor::Toolbar::drawHelpMenu()
{
    bool open = ImGui::BeginMenu("Help");
    bool hov  = ImGui::IsItemHovered(menuBarHoverFlags());
    ImVec2 r0 = ImGui::GetItemRectMin(), r1 = ImGui::GetItemRectMax();
    if (open)
    {
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, m_clrNavy);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive,  m_clrNavy);
        ImGui::Indent(m_menuIndent);
        if (ImGui::MenuItem("Contents..."))
            openUrl("./assets/manual/manual.html");
        if (ImGui::MenuItem("Object Reference..."))
            openUrl("./assets/manual/enviroment.html");
        ImGui::Separator();
        if (ImGui::MenuItem("About...")) m_showAbout = true;
        ImGui::Unindent(m_menuIndent);
        ImGui::PopStyleColor(2);
        ImGui::EndMenu();
    }
    if (hov || open) drawMenuBorder(r0, r1, open);
}

void HUD::Editor::Toolbar::drawAboutPopup()
{
    if (!m_showAbout) return;
    m_showAbout = false;
    tinyfd_messageBox("About Builder", m_aboutText.c_str(), "ok", "info", 1);
}
