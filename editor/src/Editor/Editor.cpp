#include "Editor/Editor.h"
#include "Cave/Map/Map.h"
#include "Cave/Properties/Properties.h"
#include "Camera/Camera.h"
#include "HUD/Panel.h"
#include "Utils/Counter.h"
#include "Utils/Prescale.h"
#include "HUD/Toolbar.h"
#include "Shader/Shader.h"

#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <random>
#ifdef _WIN32
#include <windows.h>
#include <dwmapi.h>
#endif
#include "tinyfiledialogs.h"
#include "Cave/Manager/File.h"
#include "Cave/Manager/Data.h"
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#if defined(__linux__) || defined(__APPLE__)
#include <unistd.h>
#include <sys/wait.h>
#endif

static std::string getExeDir() {
    std::filesystem::path exePath;
#if defined(_WIN32)
    wchar_t buf[4096];
    DWORD len = GetModuleFileNameW(nullptr, buf, 4096);
    if (len > 0) exePath = std::filesystem::path(buf);
#elif defined(__APPLE__)
    char buf[4096];
    uint32_t size = sizeof(buf);
    if (_NSGetExecutablePath(buf, &size) == 0) exePath = std::filesystem::path(buf);
#elif defined(__linux__)
    char buf[4096];
    ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (len != -1) { buf[len] = '\0'; exePath = std::filesystem::path(buf); }
#endif
    return exePath.empty() ? "." : exePath.parent_path().string();
}

static std::string getCavesDir() {
    return (std::filesystem::path(getExeDir()) / "caves" / "").string();
}

static bool customEditorPopupOpen()
{
    return ImGui::IsPopupOpen("##well_props")
        || ImGui::IsPopupOpen("##portal_props")
        || ImGui::IsPopupOpen("##genom_props")
        || ImGui::IsPopupOpen("##fish_props")
        || ImGui::IsPopupOpen("##tools_ctx");
}

static const ImVec4 kEditorBeige = { 212 / 255.f, 208 / 255.f, 200 / 255.f, 1.f };
static const ImVec4 kEditorNavy  = { 150 / 255.f, 190 / 255.f, 235 / 255.f, 1.f };
static const ImVec4 kEditorBlack = { 0.f, 0.f, 0.f, 1.f };
static const ImVec4 kEditorGray  = { 160 / 255.f, 160 / 255.f, 160 / 255.f, 1.f };
static const ImVec4 kEditorWhite = { 1.f, 1.f, 1.f, 1.f };
static const ImVec4 kSliderTrack = { 192 / 255.f, 192 / 255.f, 192 / 255.f, 1.f };
static constexpr int kMaxCaveNameLen = 64;

static std::vector<Cave::Entity::Animation> capturePreviewAnims(const Cave::Map& map)
{
    std::vector<Cave::Entity::Animation> anims(map.caveEntities.size());
    for (size_t i = 0; i < map.caveEntities.size(); ++i)
        anims[i] = map.caveEntities[i].animation();
    return anims;
}

static void restorePreviewAnim(Cave::Entity::Base& entity, const Cave::Entity::Animation& anim)
{
    entity.setAnimation(anim);
    entity.setAnimationFrame(anim.currentFrame);
}

static std::string sanitizeCaveName(const char* raw)
{
    std::string s = raw ? raw : "";
    for (char& c : s)
        if (static_cast<unsigned char>(c) < 32)
            c = ' ';
    const auto isNotSpace = [](unsigned char ch) { return !std::isspace(ch); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), isNotSpace));
    s.erase(std::find_if(s.rbegin(), s.rend(), isNotSpace).base(), s.end());
    if (static_cast<int>(s.size()) > kMaxCaveNameLen)
        s.resize(static_cast<size_t>(kMaxCaveNameLen));
    return s;
}

static void formatCaveListLabel(char* out, size_t outSize, int index, const std::string& name)
{
    std::string display = name;
    for (char& c : display)
        if (c == '#')
            c = ' ';
    if (display.empty())
        std::snprintf(out, outSize, "Level %03d", index + 1);
    else
        std::snprintf(out, outSize, "Level %03d - %s", index + 1, display.c_str());
}

static void pushEditorDialogStyle()
{
    ImGui::PushStyleColor(ImGuiCol_PopupBg, kEditorBeige);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, kEditorBeige);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, kEditorBeige);
    ImGui::PushStyleColor(ImGuiCol_Text, kEditorBlack);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, kEditorBlack);
    ImGui::PushStyleColor(ImGuiCol_Border, kEditorBlack);
    ImGui::PushStyleColor(ImGuiCol_Header, kEditorNavy);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, kEditorNavy);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, kEditorNavy);
    ImGui::PushStyleColor(ImGuiCol_Button, kEditorBeige);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kEditorNavy);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, kEditorNavy);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, kEditorWhite);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, kEditorWhite);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, kEditorWhite);
    ImGui::PushStyleColor(ImGuiCol_CheckMark, kEditorBlack);
    ImGui::PushStyleColor(ImGuiCol_Separator, kEditorGray);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.f, 8.f));
}

static void popEditorDialogStyle()
{
    ImGui::PopStyleVar(5);
    ImGui::PopStyleColor(17);
}

static bool drawWin98SliderFloat(const char* id, float* value, float lo, float hi)
{
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Min");
    ImGui::SameLine();
    const float maxLabelW = ImGui::CalcTextSize("Max").x;
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - maxLabelW - spacing);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, kSliderTrack);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, kSliderTrack);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, kSliderTrack);
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, kEditorBeige);
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, kEditorNavy);
    ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, 14.f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
    const bool changed = ImGui::SliderFloat(id, value, lo, hi, "");
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(5);
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Max");
    return changed;
}

static void drawGenomLayerPreview(const sf::Texture& tiles, sf::Shader* shader, int look, int frame, float scale = 2.f)
{
    using G = Cave::Entity::Genom;
    constexpr unsigned tile = 32u;
    const unsigned cols = tiles.getSize().x / tile;
    if (cols == 0) return;

    // Render through tint.frag so wings/eyes/mouth keep the highlight-preserve light curve
    // (vertex alpha < 0.5), matching the palette / cave draw path.
    static std::optional<sf::RenderTexture> previewRT;
    if (!previewRT.has_value()) {
        previewRT.emplace(sf::Vector2u(tile, tile));
        previewRT->setSmooth(false);
    }

    previewRT->clear(sf::Color::Transparent);
    sf::RenderStates states;
    if (shader)
        states.shader = shader;

    auto blit = [&](int tileIndex, const sf::Color& tint) {
        if (tileIndex < 0) return;
        const int tx = tileIndex % static_cast<int>(cols);
        const int ty = tileIndex / static_cast<int>(cols);
        sf::Sprite spr(tiles, sf::IntRect(
            { tx * static_cast<int>(tile), ty * static_cast<int>(tile) },
            { static_cast<int>(tile), static_cast<int>(tile) }));
        spr.setColor(tint);
        previewRT->draw(spr, states);
    };

    blit(Cave::Entity::Space::TEXTURE_INDEX, sf::Color::White);
    int layers[G::LAYER_COUNT];
    G::layerTextures(look, frame, layers);
    for (int i = 0; i < G::LAYER_COUNT; ++i) {
        if (layers[i] == Cave::Entity::NO_TEXTURE_INDEX) continue;
        blit(layers[i], G::layerTint(look, i));
    }
    previewRT->display();

    const float sz = static_cast<float>(tile) * scale;
    ImGui::Image(*previewRT, sf::Vector2f(sz, sz));
}

static bool drawGenomPartCombo(const char* label, const char* id, int* value, int maxVariant, bool allowNone)
{
    char preview[32];
    if (allowNone) {
        if (*value <= 0)
            std::snprintf(preview, sizeof(preview), "None");
        else
            std::snprintf(preview, sizeof(preview), "%s %d", label, *value);
    }
    else {
        std::snprintf(preview, sizeof(preview), "%s %d", label, *value + 1);
    }
    ImGui::TextUnformatted(label);
    ImGui::SetNextItemWidth(-1.f);
    bool changed = false;
    if (ImGui::BeginCombo(id, preview))
    {
        if (allowNone) {
            const bool sel = (*value <= 0);
            if (ImGui::Selectable("None", sel)) { *value = 0; changed = true; }
            if (sel) ImGui::SetItemDefaultFocus();
            for (int i = 1; i <= maxVariant; ++i) {
                char item[32];
                std::snprintf(item, sizeof(item), "%s %d", label, i);
                const bool s = (*value == i);
                if (ImGui::Selectable(item, s)) { *value = i; changed = true; }
                if (s) ImGui::SetItemDefaultFocus();
            }
        }
        else {
            for (int i = 0; i < maxVariant; ++i) {
                char item[32];
                std::snprintf(item, sizeof(item), "%s %d", label, i + 1);
                const bool s = (*value == i);
                if (ImGui::Selectable(item, s)) { *value = i; changed = true; }
                if (s) ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    return changed;
}

static bool imguiBlocksEditorMouse()
{
    return ImGui::GetIO().WantCaptureMouse
        || ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup);
}

void Editor::suppressEditorMouseAfterNativeDialog()
{
    m_suppressEditorMouseUntilRelease = true;
    // Drop clicks that arrived while the modal dialog owned the mouse (e.g. the
    // second half of a double-click that confirmed Open/Save).
    if (!m_window)
        return;
    while (m_window->pollEvent())
    {
    }
}

static void drawEditorPopupClickBlocker(bool extra = false)
{
    if (!customEditorPopupOpen() && !extra)
        return;

    const ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(0.f, 0.f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));
    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoFocusOnAppearing;
    if (ImGui::Begin("##editor_popup_block", nullptr, flags))
        ImGui::InvisibleButton("##editor_popup_block_hit", io.DisplaySize);
    ImGui::End();
    ImGui::PopStyleVar(2);
}

// -----------------------------------------------------------------------
// Virtual screen layout (all sizes in pixels):
//
//   |<-------- 640 ------->|<16>|<------ 120 ------>|
//   +----------------------+----+-------------------+  ---
//   |     Menu toolbar     |    |   Menu toolbar    |   20  (TOOLBAR_H)
//   +----------------------+----+-------------------+  ---
//   |                      | V  |                   |
//   |    Cave map view     | S  |   Entity panel    |  480  (MAP_H)
//   |      640 x 480       | B  |    120 wide       |
//   |                      |    |                   |
//   +----------------------+----+-------------------+  ---
//   |  Horizontal scroll   |cor |                   |   16  (SB_THICK)
//   +----------------------+----+-------------------+  ---
//
//   WIN_W = 640 + 16 + 120 = 776
//   WIN_H =  20 + 480 + 16 = 516
// -----------------------------------------------------------------------
static constexpr unsigned int WIN_W = 776u;
static constexpr unsigned int WIN_H = 516u;

static constexpr float TOOLBAR_H = 20.f;
static constexpr float MAP_W     = 640.f;
static constexpr float MAP_H     = 480.f;
static constexpr float SB_THICK  = 16.f;
static constexpr float PANEL_W   = 120.f;

static constexpr float VSB_X          = MAP_W;
static constexpr float HSB_Y          = TOOLBAR_H + MAP_H;
static constexpr float PANEL_X        = MAP_W + SB_THICK;
static constexpr float PANEL_SCREEN_H = (float)WIN_H - TOOLBAR_H;

static constexpr float VSB_TRACK_H = MAP_H;
static constexpr float HSB_TRACK_W = MAP_W;

static constexpr float VSB_EFF_Y = TOOLBAR_H + SB_THICK;
static constexpr float VSB_EFF_H = MAP_H     - 2.f * SB_THICK;
static constexpr float HSB_EFF_X = SB_THICK;
static constexpr float HSB_EFF_W = MAP_W     - 2.f * SB_THICK;

static constexpr float CAVE_VP_X = 0.f;
static constexpr float CAVE_VP_Y = TOOLBAR_H / WIN_H;
static constexpr float CAVE_VP_W = MAP_W / WIN_W;
static constexpr float CAVE_VP_H = MAP_H / WIN_H;

static constexpr float PANEL_VP_X = PANEL_X / WIN_W;
static constexpr float PANEL_VP_Y = TOOLBAR_H / WIN_H;
static constexpr float PANEL_VP_W = PANEL_W / WIN_W;
static constexpr float PANEL_VP_H = PANEL_SCREEN_H / WIN_H;

static Cave::Properties defaultCaveProperties(uint32_t width = 50, uint32_t height = 30) {
    Cave::Properties p{};
    p.width             = width;
    p.height            = height;
    p.time              = 100;
    p.quota             = 25;
    p.diamondValue      = 10;
    p.extraDiamondValue = 15;
    p.amoebaGrowthSpeed = 128;
    p.amoebaGrowthMax   = 1000;
    p.planktonGrowthMax = 1000;
    p.magicWallTime     = 20;
    p.plasmaGrowthSpeed = 1000;
    p.chumGrowthSpeed   = 128;
    p.lavaGrowthSpeed   = 128;
    p.mossGrowthSpeed   = 128;
    p.roseFrequency     = 10;
    p.genomMutations    = 50;
    p.hue               = 100;
    p.sat               = 100;
    p.lum               = 100;
    return p;
}

static char entityTypeToTile(Cave::Entity::Type type)
{
    switch (type) {
    case Cave::Entity::Type::Space:               return 0;
    case Cave::Entity::Type::Dirt:                return 1;
    case Cave::Entity::Type::Boulder:             return 2;
    case Cave::Entity::Type::Diamond:             return 3;
    case Cave::Entity::Type::Wall:                return 4;
    case Cave::Entity::Type::SolidWall:           return 5;
    case Cave::Entity::Type::Protozo:             return 7;
    case Cave::Entity::Type::CaveGull:            return 8;
    case Cave::Entity::Type::Amoeba:              return 9;
    case Cave::Entity::Type::MagicWallInactive:
    case Cave::Entity::Type::MagicWallActive:
    case Cave::Entity::Type::MagicWallUsed:       return 12;
    case Cave::Entity::Type::StartDoor:
    case Cave::Entity::Type::StartDoorOpen:       return 13;
    case Cave::Entity::Type::ExitDoor:
    case Cave::Entity::Type::ExitDoorOpen:
    case Cave::Entity::Type::ExitDoorOpening:
    case Cave::Entity::Type::ExitDoorComplete:
    case Cave::Entity::Type::ExitDoorFinished:    return 14;
    case Cave::Entity::Type::HorizontalWall:
    case Cave::Entity::Type::HorizontalWallPlaceholder: return 15;
    case Cave::Entity::Type::Detonator:
    case Cave::Entity::Type::DetonatorTriggered:
    case Cave::Entity::Type::DetonatorUsed:       return 16;
    case Cave::Entity::Type::TNT:                 return 17;
    case Cave::Entity::Type::Bomb:                return 18;
    case Cave::Entity::Type::TubeHorizontal:      return 19;
    case Cave::Entity::Type::TubeVertical:        return 20;
    case Cave::Entity::Type::TubeCross:           return 21;
    case Cave::Entity::Type::TubeRight:           return 22;
    case Cave::Entity::Type::TubeLeft:            return 23;
    case Cave::Entity::Type::TubeUp:              return 24;
    case Cave::Entity::Type::TubeDown:            return 25;
    case Cave::Entity::Type::FragileDiamond:      return 26;
    case Cave::Entity::Type::Eater:               return 27;
    case Cave::Entity::Type::Aggressor:           return 28;
    case Cave::Entity::Type::VerticalWall:
    case Cave::Entity::Type::VerticalWallPlaceholder:   return 30;
    case Cave::Entity::Type::Plasma:              return 31;
    case Cave::Entity::Type::Cilia:               return 32;
    case Cave::Entity::Type::Ore:                 return 33;
    case Cave::Entity::Type::Spinner:             return 34;
    case Cave::Entity::Type::BoulderEater:        return 35;
    case Cave::Entity::Type::Tetrapus:            return 36;
    case Cave::Entity::Type::Binocule:            return 37;
    case Cave::Entity::Type::Creep:               return 38;
    case Cave::Entity::Type::Sludg:               return 39;
    case Cave::Entity::Type::SaturatedSludg:      return 40;
    case Cave::Entity::Type::Glutton:             return 41;
    case Cave::Entity::Type::HollowDiamond:       return 42;
    case Cave::Entity::Type::TimeBomb:            return 43;
    case Cave::Entity::Type::Pyram:               return 44;
    case Cave::Entity::Type::Ruby:                return 45;
    case Cave::Entity::Type::MagicBoulder:        return 46;
    case Cave::Entity::Type::Puffer:              return 47;
    case Cave::Entity::Type::Blob:                return 48;
    case Cave::Entity::Type::Portal:              return 49;
    case Cave::Entity::Type::Mole:                return 50;
    case Cave::Entity::Type::Fan:                 return 51;
    case Cave::Entity::Type::Angel:                 return 52;
    case Cave::Entity::Type::Charger:             return 53;
    case Cave::Entity::Type::ChargerBody:         return 0;
    case Cave::Entity::Type::Well:                return 54;
    case Cave::Entity::Type::Chum:                return 55;
    case Cave::Entity::Type::GallopQueen:        return 56;
    case Cave::Entity::Type::GallopEgg:           return 57;
    case Cave::Entity::Type::Gallop:              return 58;
    case Cave::Entity::Type::PegulNormo:          return 59;
    case Cave::Entity::Type::PegulFatto:          return 60;
    case Cave::Entity::Type::PegulTallo:          return 61;
    case Cave::Entity::Type::PegulBieye:          return 62;
    case Cave::Entity::Type::PegulTrieye:         return 63;
    case Cave::Entity::Type::Fusion1:             return 64;
    case Cave::Entity::Type::Fusion2:             return 65;
    case Cave::Entity::Type::Fusion3:             return 66;
    case Cave::Entity::Type::Fusion4:             return 67;
    case Cave::Entity::Type::Fusion5:             return 70;
    case Cave::Entity::Type::Chaos:               return 71;
    case Cave::Entity::Type::Gate:                return 68;
    case Cave::Entity::Type::JimlinShipInactive:
    case Cave::Entity::Type::JimlinShipActive:    return 72;
    case Cave::Entity::Type::Jimlin1:             return 73;
    case Cave::Entity::Type::Jimlin2:             return 74;
    case Cave::Entity::Type::Jimlin3:             return 75;
    case Cave::Entity::Type::JimlinBlock:         return 76;
    case Cave::Entity::Type::Jimlin4:             return 77;
    case Cave::Entity::Type::JimlinKing:          return 78;
    case Cave::Entity::Type::PrivateGate:         return 79;
    case Cave::Entity::Type::VaultButton:         return 80;
    case Cave::Entity::Type::KingShipInactive:
    case Cave::Entity::Type::KingShipActive:      return 81;
    case Cave::Entity::Type::Singularity:         return 82;
    case Cave::Entity::Type::Ostia:               return 83;
    case Cave::Entity::Type::Murus:               return 84;
    case Cave::Entity::Type::Tera:                return 85;
    case Cave::Entity::Type::Vitus:               return 86;
    case Cave::Entity::Type::Adama:               return 87;
    case Cave::Entity::Type::Terminus:            return 88;
    case Cave::Entity::Type::Initia:              return 89;
    case Cave::Entity::Type::Nihilus:             return 90;
    case Cave::Entity::Type::JimlinDock:          return 91;
    case Cave::Entity::Type::Magma:               return 92;
    case Cave::Entity::Type::HotBoulder:          return 93;
    case Cave::Entity::Type::Lava:                return 94;
    case Cave::Entity::Type::Pyrozo:              return 95;
    case Cave::Entity::Type::PyrozoExtinguished:  return 98;
    case Cave::Entity::Type::Hellgull:            return 96;
    case Cave::Entity::Type::Charia:              return 97;
    case Cave::Entity::Type::ObsidianWall:        return 99;
    case Cave::Entity::Type::ObsidianWallCracked: return 100;
    case Cave::Entity::Type::Worm:                return 101;
    case Cave::Entity::Type::WormBody:            return 102;
    case Cave::Entity::Type::HotBoulderEater:     return 103;
    case Cave::Entity::Type::Pyrobe:              return 104;
    case Cave::Entity::Type::Predator:            return 105;
    case Cave::Entity::Type::Plankton:            return 106;
    case Cave::Entity::Type::Macow:               return 107;
    case Cave::Entity::Type::MacowEgg:            return 108;
    case Cave::Entity::Type::MacowEggCook:
    case Cave::Entity::Type::MacowEggCooked:      return 110;
    case Cave::Entity::Type::Moss:                return 109;
    case Cave::Entity::Type::Caterpillar:
    case Cave::Entity::Type::CaterpillarChrysalize: return 111;
    case Cave::Entity::Type::Butterfly:
    case Cave::Entity::Type::ButterflyRelease:    return 112;
    case Cave::Entity::Type::Chrysalis:           return 113;
    case Cave::Entity::Type::Jelly:               return 114;
    case Cave::Entity::Type::MossyBoulder:        return 115;
    case Cave::Entity::Type::TrapEmpty:           return 116;
    case Cave::Entity::Type::TrapFilling:
    case Cave::Entity::Type::TrapFull:            return 117;
    case Cave::Entity::Type::Mimic:               return 118;
    case Cave::Entity::Type::Shade:               return 119;
    case Cave::Entity::Type::Grouper:             return 120;
    case Cave::Entity::Type::Genom:               return 121;
    case Cave::Entity::Type::Landmine:            return 122;
    case Cave::Entity::Type::GenomEgg:            return 123;
    case Cave::Entity::Type::Compressor:          return 124;
    case Cave::Entity::Type::HiveMatriarch:       return 125;
    case Cave::Entity::Type::HiveLarva:           return 126;
    case Cave::Entity::Type::HiveWall:            return 127;
    case Cave::Entity::Type::HiveMatriarchWall:   return 128;
    case Cave::Entity::Type::HiveNurseryWall:     return 129;
    case Cave::Entity::Type::HiveServant:         return 130;
    case Cave::Entity::Type::HiveCollector:       return 131;
    case Cave::Entity::Type::HiveHunter:          return 132;
    case Cave::Entity::Type::HiveBuilder:         return 133;
    case Cave::Entity::Type::HiveGuard:           return 134;
    case Cave::Entity::Type::HiveDigger:          return 135;
    case Cave::Entity::Type::HiveStorageWall:     return 136;
    case Cave::Entity::Type::HiveLivingWall:      return 137;
    case Cave::Entity::Type::Water:               return 138;
    case Cave::Entity::Type::Fish:                return 139;
    case Cave::Entity::Type::Coral:               return 140;
    case Cave::Entity::Type::CoralBud:            return 141;
    case Cave::Entity::Type::Parasite:            return 142;
    case Cave::Entity::Type::Lock:                return 143;
    case Cave::Entity::Type::Key:                 return 144;
    case Cave::Entity::Type::Gravel:              return 145;
    case Cave::Entity::Type::Spinel:              return 146;
    case Cave::Entity::Type::Hourglass:           return 147;
    case Cave::Entity::Type::Emerald:             return 148;
    case Cave::Entity::Type::Lapis:               return 149;
    case Cave::Entity::Type::Agent:               return 150;
    case Cave::Entity::Type::Rose:                return 151;
    case Cave::Entity::Type::RoseFly:             return 152;
    case Cave::Entity::Type::Puppeteer:           return 156;
    case Cave::Entity::Type::Squipus:             return 157;
    case Cave::Entity::Type::Buildit:             return 158;
    case Cave::Entity::Type::Patrol:              return 159;
    case Cave::Entity::Type::Quasar:              return 160;
    case Cave::Entity::Type::Sentinel:            return 161;
    case Cave::Entity::Type::Viro:                return 162;
    case Cave::Entity::Type::ViroExplosion:       return 162;
    case Cave::Entity::Type::Shelled:             return 163;
    case Cave::Entity::Type::Snow:                return 165;
    case Cave::Entity::Type::SnowBoulder:         return 166;
    case Cave::Entity::Type::Yeti:                return 167;
    case Cave::Entity::Type::Sleeper:             return 168;
    case Cave::Entity::Type::SnowStorm:           return 169;
    case Cave::Entity::Type::Nebula:              return 170;
    case Cave::Entity::Type::NebulaRegen:         return 171;
    case Cave::Entity::Type::Elixir:              return 172;
    case Cave::Entity::Type::Soul:                return 173;
    case Cave::Entity::Type::Funnel:              return 174;
    case Cave::Entity::Type::FunnelCrazed:        return 175;
    case Cave::Entity::Type::Mesmer:              return 176;
    case Cave::Entity::Type::Paragon:             return 177;
    case Cave::Entity::Type::Zohal:               return 178;
    case Cave::Entity::Type::Sand:                return 179;
    case Cave::Entity::Type::Molder:              return 180;
    case Cave::Entity::Type::SoulBullet:          return 181;
    case Cave::Entity::Type::Radiozo:             return 182;
    case Cave::Entity::Type::HeavenGull:          return 183;
    case Cave::Entity::Type::Hydran:              return 184;
    case Cave::Entity::Type::Shale:               return 185;
    case Cave::Entity::Type::Buoya:               return 186;
    case Cave::Entity::Type::Pet:                 return 187;
    case Cave::Entity::Type::Stone:               return 188;
    case Cave::Entity::Type::Flipflop:            return 192;
    case Cave::Entity::Type::Questo:              return 193;
    case Cave::Entity::Type::SingerDoor:          return 194;
    case Cave::Entity::Type::Singer:              return 195;
    case Cave::Entity::Type::SingerBlock:         return 196;
    default:                                      return 0;
    }
}

static char entityToTile(const Cave::Entity::Base& entity)
{
    if (entity.getType() == Cave::Entity::Type::Gate
        && entity.spawnCredit == Cave::Entity::Gate::MODE_OPEN)
        return 69;
    // Rose facing is stored in the tile id so sim exit / save keeps rotation.
    if (entity.getType() == Cave::Entity::Type::Rose) {
        switch (Cave::Entity::Rose::normalizeDir(entity.direction)) {
        case Cave::Entity::Direction::RIGHT: return 153;
        case Cave::Entity::Direction::LEFT:  return 154;
        case Cave::Entity::Direction::DOWN:  return 155;
        case Cave::Entity::Direction::UP:
        default:                             return 151;
        }
    }
    // Shale rotation is stored in the tile id so undo / save keep facing.
    if (entity.getType() == Cave::Entity::Type::Shale) {
        switch (Cave::Entity::Shale::rotationDegrees(entity)) {
        case 90:  return static_cast<char>(189);
        case 180: return static_cast<char>(190);
        case 270: return static_cast<char>(191);
        default:  return static_cast<char>(185);
        }
    }
    // Bare Shelled persists as tile 164 so sim-keep / save does not re-shield it.
    if (Cave::Entity::Shelled::isBare(entity))
        return 164;
    if (entity.getType() == Cave::Entity::Type::SingerBlock)
        return static_cast<char>(Cave::Entity::SingerBlock::TILE_BASE
            + Cave::Entity::SingerBlock::note(entity));
    return entityTypeToTile(entity.getType());
}

static int countDoorTiles(const Cave::Map& map, char tileId)
{
    int n = 0;
    for (const auto& e : map.caveEntities)
        if (entityToTile(e) == tileId) ++n;
    return n;
}

static bool caveHasSingularity(const std::vector<char>& tileData)
{
    return std::any_of(tileData.begin(), tileData.end(), [](char t) { return t == 82; });
}

static bool canPlaceStartOrExitDoor(const Cave::Map& map, Cave::Entity::Type type, int index)
{
    char tileId = 0;
    if (type == Cave::Entity::Type::StartDoor) tileId = 13;
    else if (type == Cave::Entity::Type::ExitDoor) tileId = 14;
    else return true;
    if (index >= 0 && index < (int)map.caveEntities.size()
        && entityToTile(map.caveEntities[index]) == tileId)
        return true;
    return countDoorTiles(map, tileId) < Net::MaxPlayers;
}

Editor::Editor() {}

void Editor::clearLevel(Cave::Map& map)
{
    auto p = game.getCaveProperties();
    std::vector<char> tileData(p.width * p.height);
    for (int y = 0; y < (int)p.height; ++y)
        for (int x = 0; x < (int)p.width; ++x)
            tileData[y * p.width + x] =
                (x == 0 || y == 0 || x == (int)p.width - 1 || y == (int)p.height - 1) ? 5 : 1;
    map.generateMap(&p, tileData);
    map.setEditorMode();
}

void Editor::copyLevel(const Cave::Map& map)
{
    m_clipboardProperties = game.getCaveProperties();
    m_clipboardTileData.resize(map.caveEntities.size());
    for (size_t i = 0; i < map.caveEntities.size(); ++i)
        m_clipboardTileData[i] = entityToTile(map.caveEntities[i]);
    map.collectWellRecords(m_clipboardWells);
    map.collectPortalRecords(m_clipboardPortals);
    map.collectCosmicRecords(m_clipboardCosmics);
    map.collectGenomRecords(m_clipboardGenoms);
    map.collectHiveBubbleRecords(m_clipboardHiveBubbles);
    map.collectWaterUnderRecords(m_clipboardWaterUnders);
    map.collectElixirSurfaceUnderRecords(m_clipboardElixirSurfaceUnders);
    map.collectTrapFullRecords(m_clipboardTrapFulls);
    map.collectQuestoRecords(m_clipboardQuests);
    map.collectSingerBandRecords(m_clipboardSingerBands);
}

void Editor::pasteLevel(Cave::Map& map)
{
    if (m_clipboardTileData.empty()) return;
    Cave::Properties p = m_clipboardProperties;
    if (p.width == 0 || p.height == 0
        || m_clipboardTileData.size() != (size_t)(p.width * p.height))
        return;
    game.setCaveProperties(p);
    map.generateMap(&p, m_clipboardTileData, m_clipboardWells, m_clipboardPortals, m_clipboardCosmics, m_clipboardGenoms, m_clipboardHiveBubbles, m_clipboardWaterUnders, m_clipboardTrapFulls, m_clipboardElixirSurfaceUnders, m_clipboardQuests, m_clipboardSingerBands);
    map.setEditorMode();
    m_isDirty = true;
}

static bool chargerFootprintInRect(int cx, int cy, int x0, int y0, int x1, int y1)
{
    return cx - 1 >= x0 && cy - 1 >= y0 && cx + 1 <= x1 && cy + 1 <= y1;
}

static bool chargerFitsOnMap(const Cave::Map& map, int tx, int ty, int minX, int maxX, int minY, int maxY)
{
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            const int x = tx + dx;
            const int y = ty + dy;
            if (x < 0 || y < 0 || x >= map.width || y >= map.height)
                return false;
            if (x < minX || x > maxX || y < minY || y > maxY)
                return false;
        }
    }
    return map.canPlaceCharger(ty * map.width + tx);
}

void Editor::copySelection(const Cave::Map& map)
{
    if (!m_hasSelection) return;
    const int x0 = m_selX0, y0 = m_selY0, x1 = m_selX1, y1 = m_selY1;
    m_clipW = x1 - x0 + 1;
    m_clipH = y1 - y0 + 1;
    m_selectionClipboard.resize((size_t)m_clipW * (size_t)m_clipH);
    m_selectionWellPacked.assign((size_t)m_clipW * (size_t)m_clipH, 0);
    m_selectionWellCap.assign((size_t)m_clipW * (size_t)m_clipH, 0);
    m_selectionPortalPacked.assign((size_t)m_clipW * (size_t)m_clipH, 0);
    m_selectionGenomPacked.assign((size_t)m_clipW * (size_t)m_clipH, 0);
    m_selectionTrapPacked.assign((size_t)m_clipW * (size_t)m_clipH, 0);
    m_selectionTrapLook.assign((size_t)m_clipW * (size_t)m_clipH, 0);
    m_selectionQuestoPacked.assign((size_t)m_clipW * (size_t)m_clipH, -1);
    m_selectionSingerBand.assign((size_t)m_clipW * (size_t)m_clipH, -1);
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
            const int i = (y - y0) * m_clipW + (x - x0);
            const auto& e = map.caveEntities[y * map.width + x];
            const auto type = e.getType();
            if (type == Cave::Entity::Type::Charger) {
                m_selectionClipboard[i] = chargerFootprintInRect(x, y, x0, y0, x1, y1)
                    ? entityToTile(e) : 0;
            }
            else if (type == Cave::Entity::Type::ChargerBody
                || type == Cave::Entity::Type::WormBody) {
                m_selectionClipboard[i] = 0;
            }
            else {
                m_selectionClipboard[i] = entityToTile(e);
                if (type == Cave::Entity::Type::Well) {
                    m_selectionWellPacked[i] = e.targetIndex;
                    m_selectionWellCap[i] = Cave::Entity::Well::getCap(e);
                }
                if (type == Cave::Entity::Type::Portal)
                    m_selectionPortalPacked[i] = e.targetIndex;
                if (type == Cave::Entity::Type::Questo)
                    m_selectionQuestoPacked[i] = e.homeIndex;
                if (type == Cave::Entity::Type::Singer
                    || type == Cave::Entity::Type::SingerDoor
                    || type == Cave::Entity::Type::SingerBlock)
                    m_selectionSingerBand[i] = Cave::Entity::singerPersistPacked(e);
                if (type == Cave::Entity::Type::Genom
                    || type == Cave::Entity::Type::GenomEgg
                    || type == Cave::Entity::Type::Fish
                    || type == Cave::Entity::Type::Pet)
                    m_selectionGenomPacked[i] = e.spawnCredit;
                if (type == Cave::Entity::Type::TrapFull
                    || type == Cave::Entity::Type::TrapFilling) {
                    const int facing = static_cast<int>(e.direction);
                    m_selectionTrapPacked[i] = (e.spawnCredit & 0xFFFF) | ((facing & 0xFF) << 16);
                    m_selectionTrapLook[i] = e.extra;
                }
            }
        }
}

void Editor::pasteSelection(Cave::Map& map, int destX, int destY)
{
    if (m_selectionClipboard.empty() || m_clipW <= 0 || m_clipH <= 0) return;
    if (map.width < 3 || map.height < 3) return;
    const int minX = paintMin();
    const int maxX = paintMaxX(map.width);
    const int minY = paintMin();
    const int maxY = paintMaxY(map.height);
    destX = std::clamp(destX, minX, maxX);
    destY = std::clamp(destY, minY, maxY);
    saveUndoSnapshot(map);

    auto placeTile = [&](int tx, int ty, char tile, int clipI) {
        if (tile == 13 || tile == 14)
            tile = 0;
        Cave::Entity::Base e = Cave::Data::getTileEntity(tile);
        // Tile ids past 127 are negative when stored in char. Compare the unsigned id.
        const unsigned char utile = static_cast<unsigned char>(tile);
        if (utile == 54 && (size_t)clipI < m_selectionWellPacked.size()
            && m_selectionWellPacked[clipI] != 0) {
            e.targetIndex = m_selectionWellPacked[clipI];
            if ((size_t)clipI < m_selectionWellCap.size() && m_selectionWellCap[clipI] > 0)
                Cave::Entity::Well::setCap(e, m_selectionWellCap[clipI]);
        }
        if (utile == 49 && (size_t)clipI < m_selectionPortalPacked.size())
            e.targetIndex = m_selectionPortalPacked[clipI];
        if (utile == 193 && (size_t)clipI < m_selectionQuestoPacked.size()
            && m_selectionQuestoPacked[clipI] >= 0) {
            e.homeIndex = m_selectionQuestoPacked[clipI];
            e.dutyTicks = -1;
        }
        if ((utile == 194 || utile == 195 || (utile >= 196 && utile <= 207))
            && (size_t)clipI < m_selectionSingerBand.size()
            && m_selectionSingerBand[clipI] >= 0)
            Cave::Entity::applySingerPersist(e, m_selectionSingerBand[clipI]);
        if ((utile == 121 || utile == 123 || utile == 139 || utile == 187)
            && (size_t)clipI < m_selectionGenomPacked.size()
            && m_selectionGenomPacked[clipI] != 0)
            e.spawnCredit = m_selectionGenomPacked[clipI];
        if (utile == 117 && (size_t)clipI < m_selectionTrapPacked.size()) {
            const int packed = m_selectionTrapPacked[clipI];
            const auto contained = static_cast<Cave::Entity::Type>(packed & 0xFFFF);
            const auto face = static_cast<Cave::Entity::Direction>((packed >> 16) & 0xFF);
            const int look = (size_t)clipI < m_selectionTrapLook.size()
                ? m_selectionTrapLook[clipI] : 0;
            e = Cave::Entity::TrapFull(
                Cave::Entity::isTrapCapturable(contained) ? contained : Cave::Entity::Type::Protozo,
                look);
            e.direction = face;
        }
        map.placeEntity(ty * map.width + tx, e);
    };

    // Bodies copy as space. Place those first so they cannot wipe a charger /
    // worm that inflateCharger / spawnWormBodies just expanded, then drop
    // chargers and worms that still fit.
    for (int y = 0; y < m_clipH; ++y)
    {
        const int ty = destY + y;
        if (ty < minY || ty > maxY) continue;
        for (int x = 0; x < m_clipW; ++x)
        {
            const int tx = destX + x;
            if (tx < minX || tx > maxX) continue;
            const int clipI = y * m_clipW + x;
            char tile = m_selectionClipboard[clipI];
            // Charger=53, Worm=101 ? deferred so body inflate is not wiped.
            if (tile == 53 || tile == 101)
                tile = 0;
            placeTile(tx, ty, tile, clipI);
        }
    }
    for (int y = 0; y < m_clipH; ++y)
    {
        const int ty = destY + y;
        if (ty < minY || ty > maxY) continue;
        for (int x = 0; x < m_clipW; ++x)
        {
            const int tx = destX + x;
            if (tx < minX || tx > maxX) continue;
            const int clipI = y * m_clipW + x;
            if (m_selectionClipboard[clipI] != 53)
                continue;
            if (!chargerFitsOnMap(map, tx, ty, minX, maxX, minY, maxY))
                continue;
            placeTile(tx, ty, 53, clipI);
        }
    }
    for (int y = 0; y < m_clipH; ++y)
    {
        const int ty = destY + y;
        if (ty < minY || ty > maxY) continue;
        for (int x = 0; x < m_clipW; ++x)
        {
            const int tx = destX + x;
            if (tx < minX || tx > maxX) continue;
            const int clipI = y * m_clipW + x;
            if (m_selectionClipboard[clipI] != 101)
                continue;
            placeTile(tx, ty, 101, clipI);
        }
    }
    map.setEditorMode();
    m_selX0 = destX;
    m_selY0 = destY;
    m_selX1 = std::min(maxX, destX + m_clipW - 1);
    m_selY1 = std::min(maxY, destY + m_clipH - 1);
    m_hasSelection = true;
}

void Editor::syncCurrentCave(Cave::Map& map, Cave::File& loadedFile, int currentCaveIndex)
{
    if (m_simulating) return;
    if (currentCaveIndex < 0 || currentCaveIndex >= (int)loadedFile.caves.size()) return;
    Cave::Data& cave = loadedFile.caves[currentCaveIndex];
    cave.properties = game.getCaveProperties();
    map.finalizeCoralBudsForEditor();
    cave.tileData.resize(map.caveEntities.size());
    for (size_t i = 0; i < map.caveEntities.size(); ++i)
        cave.tileData[i] = entityToTile(map.caveEntities[i]);
    map.collectWellRecords(cave.wells);
    map.collectPortalRecords(cave.portals);
    map.collectCosmicRecords(cave.cosmics);
    map.collectGenomRecords(cave.genoms);
    map.collectHiveBubbleRecords(cave.hiveBubbles);
    map.collectWaterUnderRecords(cave.waterUnders);
    map.collectElixirSurfaceUnderRecords(cave.elixirSurfaceUnders);
    map.collectTrapFullRecords(cave.trapFulls);
    map.collectQuestoRecords(cave.quests);
    map.collectSingerBandRecords(cave.singerBands);
}

void Editor::insertLevel(Cave::Map& map, Cave::File& loadedFile, int& currentCaveIndex)
{
    syncCurrentCave(map, loadedFile, currentCaveIndex);

    Cave::Properties p = defaultCaveProperties();

    Cave::Data newCave;
    newCave.properties = p;
    newCave.tileData.assign(p.width * p.height, 1);
    for (int y = 0; y < (int)p.height; ++y)
        for (int x = 0; x < (int)p.width; ++x)
            if (x == 0 || y == 0 || x == (int)p.width - 1 || y == (int)p.height - 1)
                newCave.tileData[y * p.width + x] = 5;

    loadedFile.caves.insert(loadedFile.caves.begin() + currentCaveIndex + 1, std::move(newCave));
    ++currentCaveIndex;

    const Cave::Data& cave = loadedFile.caves[currentCaveIndex];
    game.setCaveProperties(cave.properties);
    map.generateMap(&cave.properties, cave.tileData, cave.wells, cave.portals, cave.cosmics, cave.genoms, cave.hiveBubbles, cave.waterUnders, cave.trapFulls, cave.elixirSurfaceUnders, cave.quests, cave.singerBands);
    map.setEditorMode();
}

void Editor::checkSaveWarnings(const Cave::File& loadedFile)
{
    std::vector<int> missingDoorLevels;
    std::vector<int> mismatchLevels;
    missingDoorLevels.reserve(loadedFile.caves.size());
    mismatchLevels.reserve(loadedFile.caves.size());

    for (int i = 0; i < (int)loadedFile.caves.size(); ++i)
    {
        const auto& tileData = loadedFile.caves[i].tileData;
        if (caveHasSingularity(tileData)) continue;

        const int startCount = (int)std::count(tileData.begin(), tileData.end(), 13);
        const int exitCount  = (int)std::count(tileData.begin(), tileData.end(), 14);
        if (startCount == 0 || exitCount == 0)
            missingDoorLevels.push_back(i + 1);
        if (startCount != exitCount)
            mismatchLevels.push_back(i + 1);
    }

    auto appendLevels = [](std::string& out, const std::vector<int>& levels) {
        for (size_t i = 0; i < levels.size(); ++i) {
            if (i) out += ',';
            out += std::to_string(levels[i]);
        }
    };

    if (!missingDoorLevels.empty()) {
        std::string msg = "Missing doors on level ";
        appendLevels(msg, missingDoorLevels);
        msg += '.';
        tinyfd_messageBox("Save Warning", msg.c_str(), "ok", "warning", 1);
    }
    if (!mismatchLevels.empty()) {
        std::string msg = "Multiplayer needs the same number of start and exit doors on level ";
        appendLevels(msg, mismatchLevels);
        msg += '.';
        tinyfd_messageBox("Save Warning", msg.c_str(), "ok", "warning", 1);
    }
}

bool Editor::checkUnsavedChanges(Cave::Map& map, Cave::File& loadedFile, int currentCaveIndex)
{
    if (!m_isDirty) return true;

    std::string filename = m_savedFilePath.empty() ? "Untitled" : [&]() {
        size_t sep = m_savedFilePath.find_last_of("\\/");
        return (sep != std::string::npos) ? m_savedFilePath.substr(sep + 1) : m_savedFilePath;
    }();

    std::string msg = "Save changes to " + filename;
    // tinyfd returns: 1=yes, 2=no, 0=cancel
    int result = tinyfd_messageBox("Unsaved Changes", msg.c_str(), "yesnocancel", "warning", 0);

    if (result == 0) return false;
    if (result == 1)
    {
        // Same missing-door warnings as File?Save, shown when exiting/new/open wants to save.
        syncCurrentCave(map, loadedFile, currentCaveIndex);
        checkSaveWarnings(loadedFile);
        saveFile(map, loadedFile, currentCaveIndex, false);
        // If still dirty, the user cancelled the save dialog ? don't proceed
        if (m_isDirty) return false;
    }
    return true;
}

void Editor::saveFileAs(Cave::Map& map, Cave::File& loadedFile, int currentCaveIndex, bool showDoorWarnings)
{
    syncCurrentCave(map, loadedFile, currentCaveIndex);

    const char* filterPatterns[] = {"*.cav"};
    // Use a full path including a placeholder filename so Windows common dialog
    // opens at the caves directory regardless of its remembered last-used location.
    std::string defaultPathStr = m_savedFilePath.empty()
        ? (std::filesystem::path(getCavesDir()) / "untitled.cav").string()
        : m_savedFilePath;
    const char* result = tinyfd_saveFileDialog("Save Cave File", defaultPathStr.c_str(), 1, filterPatterns, "Cave Files");
    suppressEditorMouseAfterNativeDialog();
    if (!result) return;

    try
    {
        m_savedFilePath = result;
        if (std::filesystem::path(m_savedFilePath).extension() != ".cav")
            m_savedFilePath += ".cav";
        Cave::File::saveToFile(loadedFile, m_savedFilePath);
        m_isDirty = false;

        size_t sep = m_savedFilePath.find_last_of("/\\");
        loadedFile.filename = (sep != std::string::npos)
            ? m_savedFilePath.substr(sep + 1)
            : m_savedFilePath;

        if (showDoorWarnings)
            checkSaveWarnings(loadedFile);
    }
    catch (const std::exception& e)
    {
        tinyfd_messageBox("Error saving cave file", e.what(), "ok", "error", 1);
    }
}

void Editor::saveFile(Cave::Map& map, Cave::File& loadedFile, int currentCaveIndex, bool showDoorWarnings)
{
    if (m_savedFilePath.empty())
    {
        saveFileAs(map, loadedFile, currentCaveIndex, showDoorWarnings);
        return;
    }

    syncCurrentCave(map, loadedFile, currentCaveIndex);
    try
    {
        Cave::File::saveToFile(loadedFile, m_savedFilePath);
        m_isDirty = false;
        if (showDoorWarnings)
            checkSaveWarnings(loadedFile);
    }
    catch (const std::exception& e)
    {
        tinyfd_messageBox("Error saving cave file", e.what(), "ok", "error", 1);
    }
}

void Editor::deleteLevel(Cave::Map& map, Cave::File& loadedFile, int& currentCaveIndex)
{
    if ((int)loadedFile.caves.size() <= 1) return;

    loadedFile.caves.erase(loadedFile.caves.begin() + currentCaveIndex);
    currentCaveIndex = std::max(0, currentCaveIndex - 1);

    const Cave::Data& cave = loadedFile.caves[currentCaveIndex];
    game.setCaveProperties(cave.properties);
    map.generateMap(&cave.properties, cave.tileData, cave.wells, cave.portals, cave.cosmics, cave.genoms, cave.hiveBubbles, cave.waterUnders, cave.trapFulls, cave.elixirSurfaceUnders, cave.quests, cave.singerBands);
    map.setEditorMode();
}

void Editor::actionNewFile()            { m_doNewFile       = true; }
void Editor::actionOpenFile()           { m_doOpenFile      = true; }
void Editor::actionSaveFile()           { m_doSaveFile      = true; }
void Editor::actionSaveFileAs()         { m_doSaveFileAs    = true; }
void Editor::actionExit()               { m_doExit          = true; }
void Editor::actionNextLevel()          { m_doNextLevel     = true; }
void Editor::actionPrevLevel()          { m_doPrevLevel     = true; }
void Editor::actionInsertLevel()        { m_doInsertLevel   = true; }
void Editor::actionDeleteLevel()        { m_doDeleteLevel   = true; }
void Editor::actionClearLevel()         { m_doClearLevel    = true; }
void Editor::actionCopyLevel()          { m_doCopyLevel     = true; }
void Editor::actionPasteLevel()         { m_doPasteLevel    = true; }
void Editor::actionCopySelection()      { m_doCopySelection = true; }
void Editor::actionPasteSelection()     { m_doPasteSelection = true; }
void Editor::actionRandomDist()         { m_doRandomDist    = true; }
void Editor::actionShowSettings()       { m_doShowSettings  = true; }
void Editor::actionShowCaveProperties() { m_doShowCaveProps = true; }
void Editor::actionShowCavesList()      { m_showCavesList = true; m_cavesListIgnoreClick = 2; }
void Editor::actionSetSmallBlocks(bool small_blocks) {
    m_smallBlocks = small_blocks;
    m_viewZoom = small_blocks ? 0.5f : 1.f;
}
void Editor::actionTest()               { m_doTest = true; }
void Editor::actionSimulate()           { m_doSimulate = true; }

void Editor::actionOpenSimSpeedMenu()
{
    if (!m_simulating) return;
    m_openSimSpeedMenu = true;
}

void Editor::setSimSpeed(int speed)
{
    if (speed <= 0) m_simSpeed = 0;
    else if (speed == 2) m_simSpeed = 2;
    else if (speed >= 10) m_simSpeed = 10;
    else m_simSpeed = 1;
}
void Editor::actionUndo()               { m_doUndo = true; }
void Editor::actionRedo()               { m_doRedo = true; }

void Editor::clearUndoHistory()
{
    m_undoStack.clear();
    m_redoStack.clear();
}

void Editor::saveUndoSnapshot(Cave::Map& map)
{
    if (m_simulating) return;
    m_isDirty = true;
    if (!m_activeFile || !m_activeCaveIndex) return;
    syncCurrentCave(map, *m_activeFile, *m_activeCaveIndex);
    m_undoStack.push_back({ m_activeFile->caves, *m_activeCaveIndex, capturePreviewAnims(map) });
    m_redoStack.clear();
}

void Editor::applyEditorSnapshot(const EditorSnapshot& snap, Cave::Map& map, Cave::File& loadedFile, int& currentCaveIndex)
{
    m_cavesListRename = -1;
    if (snap.caves.empty()) {
        loadedFile.caves = snap.caves;
        return;
    }

    const int prevCave = currentCaveIndex;
    const int prevW = map.width;
    const int prevH = map.height;
    const auto liveAnims = capturePreviewAnims(map);
    std::vector<Cave::Entity::Type> liveTypes(map.caveEntities.size());
    for (size_t i = 0; i < map.caveEntities.size(); ++i)
        liveTypes[i] = map.caveEntities[i].getType();

    loadedFile.caves = snap.caves;
    currentCaveIndex = std::clamp(snap.currentCaveIndex, 0, (int)loadedFile.caves.size() - 1);
    const Cave::Data& cave = loadedFile.caves[currentCaveIndex];
    game.setCaveProperties(cave.properties);
    auto p = game.getCaveProperties();
    map.generateMap(&p, cave.tileData, cave.wells, cave.portals, cave.cosmics, cave.genoms, cave.hiveBubbles, cave.waterUnders, cave.trapFulls, cave.elixirSurfaceUnders, cave.quests, cave.singerBands);
    map.setEditorMode();

    const bool sameLayout = prevCave == currentCaveIndex && prevW == map.width && prevH == map.height;
    for (size_t i = 0; i < map.caveEntities.size(); ++i) {
        const bool keepLive = sameLayout && i < liveTypes.size()
            && map.caveEntities[i].getType() == liveTypes[i];
        if (keepLive)
            restorePreviewAnim(map.caveEntities[i], liveAnims[i]);
        else if (i < snap.previewAnims.size())
            restorePreviewAnim(map.caveEntities[i], snap.previewAnims[i]);
    }
}

void Editor::startSimulate(Cave::Map& map)
{
    if (m_simulating || !m_activeFile || !m_activeCaveIndex) return;
    if (!game.soundManager.soundsLoaded())
        game.soundManager.loadAllSounds(false);
    game.imageManager.loadAllImages();
    syncCurrentCave(map, *m_activeFile, *m_activeCaveIndex);
    m_simulateSnap = { m_activeFile->caves, *m_activeCaveIndex, capturePreviewAnims(map) };
    map.applyRuntimeProperties(game.getCaveProperties());
    map.prepareForPlay();
    map.setEditorSimulate(true);
    m_simulating = true;
    m_simSpeed = 1;
}

void Editor::stopSimulate(Cave::Map& map, Cave::File& loadedFile, int& currentCaveIndex, bool allowCancel)
{
    if (!m_simulating) return;

    // tinyfd returns: 1=yes, 2=no, 0=cancel (cancel only when allowCancel)
    const int keep = tinyfd_messageBox(
        "Simulate",
        allowCancel
            ? "Keep the changes that happened during Simulate?\n\n"
              "Yes keeps them in the editor so you can save.\n"
              "No reverts to how the cave was before Simulate.\n"
              "Cancel keeps the simulation running."
            : "Keep the changes that happened during Simulate?\n\n"
              "Yes keeps them in the editor so you can save.\n"
              "No reverts to how the cave was before Simulate.",
        allowCancel ? "yesnocancel" : "yesno",
        "question",
        0);

    if (allowCancel && keep == 0)
        return; // Cancel ? leave Simulate running

    m_simulating = false;
    if (keep == 1)
    {
        m_undoStack.push_back(std::move(m_simulateSnap));
        m_redoStack.clear();
        m_isDirty = true;
        m_simulateSnap = {};
        syncCurrentCave(map, loadedFile, currentCaveIndex);
        if (currentCaveIndex >= 0 && currentCaveIndex < (int)loadedFile.caves.size())
        {
            const Cave::Data& cave = loadedFile.caves[currentCaveIndex];
            game.setCaveProperties(cave.properties);
            auto p = game.getCaveProperties();
            map.generateMap(&p, cave.tileData, cave.wells, cave.portals, cave.cosmics, cave.genoms, cave.hiveBubbles, cave.waterUnders, cave.trapFulls, cave.elixirSurfaceUnders, cave.quests, cave.singerBands);
        }
        map.setEditorMode();
        return;
    }

    applyEditorSnapshot(m_simulateSnap, map, loadedFile, currentCaveIndex);
    for (size_t i = 0; i < map.caveEntities.size() && i < m_simulateSnap.previewAnims.size(); ++i)
        restorePreviewAnim(map.caveEntities[i], m_simulateSnap.previewAnims[i]);
    m_simulateSnap = {};
    // Snap restore can reapply mid-sim attack frames via keepLive ? force idle.
    map.clearQuasarAttackState();
    map.clearViroSimState();
}

void Editor::reorderCaves(Cave::File& loadedFile, int& currentCaveIndex, int from, int to)
{
    const int n = (int)loadedFile.caves.size();
    if (from < 0 || to < 0 || from >= n || to >= n || from == to) return;
    if (from < to)
        std::rotate(loadedFile.caves.begin() + from, loadedFile.caves.begin() + from + 1, loadedFile.caves.begin() + to + 1);
    else
        std::rotate(loadedFile.caves.begin() + to, loadedFile.caves.begin() + from, loadedFile.caves.begin() + from + 1);

    if (currentCaveIndex == from)
        currentCaveIndex = to;
    else if (from < to)
    {
        if (currentCaveIndex > from && currentCaveIndex <= to)
            --currentCaveIndex;
    }
    else if (currentCaveIndex >= to && currentCaveIndex < from)
        ++currentCaveIndex;
}

void Editor::drawCavesListWindow(int currentCaveIndex, Cave::File& loadedFile)
{
    if (!m_showCavesList)
    {
        if (m_cavesListRename >= 0)
        {
            m_cavesListRenameCommit = m_cavesListRename;
            m_cavesListRenameCommitName = sanitizeCaveName(m_cavesListRenameBuf);
            m_cavesListRename = -1;
        }
        return;
    }

    const int caveCount = static_cast<int>(loadedFile.caves.size());
    if (m_cavesListRename >= caveCount)
        m_cavesListRename = -1;

    auto beginRename = [&](int i)
    {
        if (i < 0 || i >= caveCount) return;
        m_cavesListRename = i;
        m_cavesListRenameFocus = true;
        std::snprintf(m_cavesListRenameBuf, sizeof(m_cavesListRenameBuf), "%s",
            loadedFile.caves[i].name.c_str());
    };
    auto finishRename = [&](bool apply)
    {
        if (m_cavesListRename < 0) return;
        if (apply)
        {
            m_cavesListRenameCommit = m_cavesListRename;
            m_cavesListRenameCommitName = sanitizeCaveName(m_cavesListRenameBuf);
        }
        m_cavesListRename = -1;
    };

    ImGui::SetNextWindowSize(ImVec2(320.f, 280.f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(280.f, 120.f), ImVec2(FLT_MAX, FLT_MAX));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, kEditorBeige);
    ImGui::PushStyleColor(ImGuiCol_TitleBg, kEditorBeige);
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, kEditorBeige);
    ImGui::PushStyleColor(ImGuiCol_TitleBgCollapsed, kEditorBeige);
    ImGui::PushStyleColor(ImGuiCol_Text, kEditorBlack);
    ImGui::PushStyleColor(ImGuiCol_Border, kEditorBlack);
    ImGui::PushStyleColor(ImGuiCol_Header, kEditorNavy);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, kEditorNavy);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, kEditorNavy);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, kEditorBeige);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, kEditorBeige);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, kEditorGray);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.f, 6.f));

    bool overList = false;
    bool overCtx = false;
    if (ImGui::Begin("Caves List", &m_showCavesList, ImGuiWindowFlags_NoCollapse))
    {
        // Include scrollbar + resize borders. IsWindowHovered alone misses those
        // chrome hits, so click-outside dismiss was closing the list.
        overList = ImGui::IsWindowHovered(
            ImGuiHoveredFlags_RootAndChildWindows
            | ImGuiHoveredFlags_AllowWhenBlockedByPopup
            | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        {
            const ImVec2 wp = ImGui::GetWindowPos();
            const ImVec2 ws = ImGui::GetWindowSize();
            const ImVec2 mp = ImGui::GetIO().MousePos;
            constexpr float kEdge = 8.f;
            if (mp.x >= wp.x - kEdge && mp.y >= wp.y - kEdge
                && mp.x <= wp.x + ws.x + kEdge && mp.y <= wp.y + ws.y + kEdge)
                overList = true;
        }
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, kEditorNavy);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, kEditorNavy);
        for (int i = 0; i < caveCount; ++i)
        {
            char label[96];
            formatCaveListLabel(label, sizeof(label), i, loadedFile.caves[i].name);
            const bool selected = (i == currentCaveIndex);
            ImGui::PushID(i);
            if (m_cavesListRename == i)
            {
                ImGui::BeginGroup();
                ImGui::AlignTextToFramePadding();
                ImGui::Text("Level %03d -", i + 1);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                ImGui::PushStyleColor(ImGuiCol_FrameBg, kEditorWhite);
                ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, kEditorWhite);
                ImGui::PushStyleColor(ImGuiCol_FrameBgActive, kEditorWhite);
                if (m_cavesListRenameFocus)
                {
                    ImGui::SetKeyboardFocusHere();
                    m_cavesListRenameFocus = false;
                }
                const bool enter = ImGui::InputText("##rename", m_cavesListRenameBuf,
                    sizeof(m_cavesListRenameBuf),
                    ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
                const bool deactivated = ImGui::IsItemDeactivatedAfterEdit();
                const bool escape = ImGui::IsKeyPressed(ImGuiKey_Escape, false);
                const bool itemActive = ImGui::IsItemActive();
                ImGui::PopStyleColor(3);
                ImGui::EndGroup();
                overList = overList || itemActive;
                if (enter)
                    finishRename(true);
                else if (deactivated)
                    finishRename(!escape);
                if (ImGui::BeginDragDropTarget())
                {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CAVE_LIST_IDX"))
                    {
                        if (payload->DataSize == sizeof(int))
                        {
                            m_cavesListMoveFrom = *static_cast<const int*>(payload->Data);
                            m_cavesListMoveTo = i;
                        }
                    }
                    ImGui::EndDragDropTarget();
                }
            }
            else
            {
                if (ImGui::Selectable(label, selected))
                {
                    if (!ImGui::IsMouseDragging(ImGuiMouseButton_Left))
                        m_cavesListGoTo = i;
                }
                if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                    beginRename(i);
                if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceNoDisableHover))
                {
                    ImGui::SetDragDropPayload("CAVE_LIST_IDX", &i, sizeof(int));
                    ImGui::TextUnformatted(label);
                    ImGui::EndDragDropSource();
                }
                if (ImGui::BeginDragDropTarget())
                {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CAVE_LIST_IDX"))
                    {
                        if (payload->DataSize == sizeof(int))
                        {
                            m_cavesListMoveFrom = *static_cast<const int*>(payload->Data);
                            m_cavesListMoveTo = i;
                        }
                    }
                    ImGui::EndDragDropTarget();
                }
            }
            if (ImGui::BeginPopupContextItem("##caves_list_ctx"))
            {
                overCtx = ImGui::IsWindowHovered(
                    ImGuiHoveredFlags_AllowWhenBlockedByPopup);
                ImGui::PushStyleColor(ImGuiCol_PopupBg, kEditorBeige);
                ImGui::PushStyleColor(ImGuiCol_HeaderHovered, kEditorNavy);
                ImGui::PushStyleColor(ImGuiCol_HeaderActive, kEditorNavy);
                ImGui::Indent(20.f);
                if (ImGui::MenuItem("Rename"))
                    beginRename(i);
                if (ImGui::MenuItem("Duplicate"))
                    m_cavesListDup = i;
                const bool canDelete = caveCount > 1;
                if (ImGui::MenuItem("Delete", nullptr, false, canDelete))
                    m_cavesListDel = i;
                ImGui::Unindent(20.f);
                ImGui::PopStyleColor(3);
                ImGui::EndPopup();
            }
            ImGui::PopID();
        }
        if (m_cavesListRename < 0
            && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)
            && ImGui::IsKeyPressed(ImGuiKey_F2)
            && currentCaveIndex >= 0 && currentCaveIndex < caveCount)
            beginRename(currentCaveIndex);
        ImGui::PopStyleColor(2);
    }
    ImGui::End();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(12);

    if (!m_showCavesList && m_cavesListRename >= 0)
        finishRename(true);

    if (m_cavesListIgnoreClick > 0)
        --m_cavesListIgnoreClick;
    else if ((ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseClicked(ImGuiMouseButton_Right))
        && !overList && !overCtx && ImGui::GetDragDropPayload() == nullptr)
        m_showCavesList = false;
}

void Editor::actionChangeCursor(sf::Cursor::Type type)
{
    if (!m_window) return;
    sf::Cursor cursor(type);
    m_window->setMouseCursor(cursor);
}

void Editor::handleShortcuts(const sf::Event::KeyPressed& e, HUD::Editor::Panel* editorPanel)
{
    using Key = sf::Keyboard::Key;
    const bool ctrl = e.control;

    if (ctrl && !e.shift && e.code == Key::Z) { actionUndo(); return; }
    if (ctrl && !e.shift && e.code == Key::Y) { actionRedo(); return; }

    if (ImGui::GetIO().WantCaptureKeyboard) return;

    if (ctrl)
    {
        if (e.shift)
        {
            switch (e.code)
            {
            case Key::C: actionCopyLevel();  break;
            case Key::V: actionPasteLevel(); break;
            default: break;
            }
        }
        else
        {
            switch (e.code)
            {
            case Key::N: actionNewFile();            break;
            case Key::O: actionOpenFile();           break;
            case Key::S: actionSaveFile();           break;
            case Key::A: actionSaveFileAs();         break;
            case Key::T: actionTest();               break;
            case Key::Z: actionUndo();               break;
            case Key::Y: actionRedo();               break;
            case Key::U: actionUndo();               break;
            case Key::C: actionCopySelection();      break;
            case Key::V: actionPasteSelection();     break;
            case Key::L: actionClearLevel();         break;
            case Key::P: actionShowCaveProperties();          break;
            case Key::R: actionRandomDist();                  break;
            case Key::D: m_developerMode = !m_developerMode;  break;
            default: break;
            }
        }
    }
    else
    {
        switch (e.code)
        {
        case Key::Escape:   m_hasSelection = false; break;
        case Key::Insert:   actionInsertLevel(); break;
        case Key::Delete:   actionDeleteLevel(); break;
        case Key::Add:      actionNextLevel();   break;
        case Key::Subtract: actionPrevLevel();   break;
        case Key::Num1: editorPanel->selectType(0, 0); break; // Space
        case Key::Num2: editorPanel->selectType(1, 0); break; // Dirt
        case Key::Num3: editorPanel->selectType(2, 0); break; // Boulder
        case Key::Num4: editorPanel->selectType(0, 1); break; // Diamond
        case Key::Num5: editorPanel->selectType(0, 2); break; // Wall
        case Key::Num6: editorPanel->selectType(1, 2); break; // Solid Wall
        case Key::Num7: editorPanel->selectType(2, 2); break; // Magic Wall
        case Key::Num8: editorPanel->selectType(0, 4); break; // Protozo
        case Key::Num9: editorPanel->selectType(1, 4); break; // Cave Gull
        case Key::Num0: editorPanel->selectType(2, 5); break; // Amoeba
        default: break;
        }
    }
}

static std::vector<sf::Vector2i> lineFillRight(sf::Vector2i start, sf::Vector2i end)
{
    std::vector<sf::Vector2i> pts;
    int dx = std::abs(end.x - start.x), dy = std::abs(end.y - start.y);
    int sx = (start.x < end.x) ? 1 : -1, sy = (start.y < end.y) ? 1 : -1;
    int err = dx - dy;
    bool t = false;
    for (;;) {
        pts.push_back(start);
        if (start == end) break;
        int e2 = 2 * err;
        if (!t && e2 > -dy) {
            err -= dy;
            start.x += sx;
        }
        if (t && e2 <  dx) {
            err += dx;
            start.y += sy;
        }
        t = !t;
    }
    return pts;
}

bool Editor::run()
{
#ifdef _WIN32
    RECT workArea{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    const unsigned startW = workArea.right > workArea.left
        ? static_cast<unsigned>(workArea.right - workArea.left) : WIN_W;
    const unsigned startH = workArea.bottom > workArea.top
        ? static_cast<unsigned>(workArea.bottom - workArea.top) : WIN_H;
    sf::RenderWindow window(sf::VideoMode(sf::Vector2u(startW, startH)), EDITOR_NAME);
#else
    sf::RenderWindow window(sf::VideoMode(sf::Vector2u(WIN_W, WIN_H)), EDITOR_NAME);
#endif
    m_window = &window;
    window.setVisible(false);
#ifdef _WIN32
    if (HWND hwnd = static_cast<HWND>(window.getNativeHandle()))
        ShowWindow(hwnd, SW_HIDE);
    window.setVisible(false);
#endif
    window.setFramerateLimit(60);
    sf::RenderTexture rt(sf::Vector2u(WIN_W, WIN_H));
    rt.setSmooth(false);

    sf::Image smallIcon, largeIcon;
    (void)smallIcon.loadFromFile("./assets/icons/DiggingJimBuilder/small_png.png");
    (void)largeIcon.loadFromFile("./assets/icons/DiggingJimBuilder/large_png.png");

    auto applyIcons = [&]()
    {
        if (!largeIcon.getSize().x) return;
        window.setIcon(largeIcon);
#ifdef _WIN32
        HWND hwnd = window.getNativeHandle();
        DWM_WINDOW_CORNER_PREFERENCE pref = DWMWCP_DONOTROUND;
        DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &pref, sizeof(pref));
        if (smallIcon.getSize().x)
        {
            const sf::Vector2u sz = smallIcon.getSize();
            BITMAPV5HEADER bi  = {};
            bi.bV5Size         = sizeof(bi);
            bi.bV5Width        = (LONG)sz.x;
            bi.bV5Height       = -(LONG)sz.y;
            bi.bV5Planes       = 1;
            bi.bV5BitCount     = 32;
            bi.bV5Compression  = BI_BITFIELDS;
            bi.bV5RedMask      = 0x00FF0000;
            bi.bV5GreenMask    = 0x0000FF00;
            bi.bV5BlueMask     = 0x000000FF;
            bi.bV5AlphaMask    = 0xFF000000;
            void* pBits = nullptr;
            HDC hdc = GetDC(nullptr);
            HBITMAP hBmp = CreateDIBSection(hdc, (BITMAPINFO*)&bi, DIB_RGB_COLORS, &pBits, nullptr, 0);
            ReleaseDC(nullptr, hdc);
            if (hBmp)
            {
                const uint8_t* src = smallIcon.getPixelsPtr();
                uint8_t* dst = static_cast<uint8_t*>(pBits);
                for (uint32_t i = 0; i < sz.x * sz.y; ++i)
                {
                    dst[i*4+0] = src[i*4+2];
                    dst[i*4+1] = src[i*4+1];
                    dst[i*4+2] = src[i*4+0];
                    dst[i*4+3] = src[i*4+3];
                }
                HBITMAP hMask = CreateBitmap((int)sz.x, (int)sz.y, 1, 1, nullptr);
                ICONINFO ii = {};
                ii.fIcon    = TRUE;
                ii.hbmColor = hBmp;
                ii.hbmMask  = hMask;
                HICON hSmall = CreateIconIndirect(&ii);
                if (hSmall) SendMessage(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)hSmall);
                DeleteObject(hBmp);
                DeleteObject(hMask);
            }
        }
#endif
    };

    auto maximizeWindow = [&]()
    {
#ifdef _WIN32
        HWND hwnd = static_cast<HWND>(window.getNativeHandle());
        if (hwnd)
            ShowWindow(hwnd, SW_SHOWMAXIMIZED);
#else
        const sf::Vector2u desk = sf::VideoMode::getDesktopMode().size;
        window.setSize(desk);
#endif
    };

    auto maximizeHidden = [&]()
    {
#ifdef _WIN32
        HWND hwnd = static_cast<HWND>(window.getNativeHandle());
        if (hwnd)
        {
            RECT wa{};
            SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
            SetWindowLongPtr(hwnd, GWL_STYLE, GetWindowLongPtr(hwnd, GWL_STYLE) | WS_MAXIMIZE);
            SetWindowPos(hwnd, nullptr, wa.left, wa.top,
                wa.right - wa.left, wa.bottom - wa.top,
                SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_HIDEWINDOW);
        }
#endif
        window.setVisible(false);
    };

    applyIcons();

    (void)ImGui::SFML::Init(window, /* loadDefaultFont= */ false);

    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->AddFontFromFileTTF("./assets/fonts/tahoma.ttf", 12.f);
    (void)ImGui::SFML::UpdateFontTexture();

    bool isFullscreen = false;
    sf::Clock deltaClock;

    auto toggleFullscreen = [&]()
    {
        ImGui::SFML::Shutdown();
        // Reset to arrow before window.create() ? SFML reapplies the stored cursor
        // during window recreation, and a stale X11 cursor XID causes BadCursor on Linux/WSL.
        { sf::Cursor arrow(sf::Cursor::Type::Arrow); window.setMouseCursor(arrow); }
        if (!isFullscreen)
        {
            const auto& modes = sf::VideoMode::getFullscreenModes();
            sf::VideoMode fsMode = modes.empty() ? sf::VideoMode::getDesktopMode() : modes[0];
            window.create(fsMode, EDITOR_NAME, sf::State::Fullscreen);
            isFullscreen = true;
        }
        else
        {
            window.create(sf::VideoMode(sf::Vector2u(WIN_W, WIN_H)), EDITOR_NAME);
            isFullscreen = false;
        }
        window.setFramerateLimit(60);
        applyIcons();
        { sf::Cursor arrow(sf::Cursor::Type::Arrow); window.setMouseCursor(arrow); }
        (void)ImGui::SFML::Init(window, /* loadDefaultFont= */ false);
        ImGui::GetIO().Fonts->AddFontFromFileTTF("./assets/fonts/tahoma.ttf", 12.f);
        (void)ImGui::SFML::UpdateFontTexture();

        ImGui::SFML::Update(window, sf::Time::Zero);
        ImGui::GetIO().DisplaySize = ImVec2((float)WIN_W, (float)WIN_H);
        ImGui::EndFrame();
        deltaClock.restart();
    };

    auto makeWindowView = [&]() -> sf::View
    {
        return sf::View(sf::FloatRect(sf::Vector2f(0.f, 0.f),
                                      sf::Vector2f((float)WIN_W, (float)WIN_H)));
    };

    auto windowToVirtual = [&](sf::Vector2i winPos) -> sf::Vector2f
    {
        return window.mapPixelToCoords(winPos, makeWindowView());
    };

    game.imageManager.loadEditorImages();

    Shader::Shader shaderManager(&game);
    shaderManager.loadAllShaders();

    constexpr int CAVE_W = 50;
    constexpr int CAVE_H = 30;

    {
        Cave::Properties p = defaultCaveProperties(CAVE_W, CAVE_H);
        game.setCaveProperties(p);
    }

    std::vector<char> tileData(CAVE_W * CAVE_H);
    for (int y = 0; y < CAVE_H; ++y)
        for (int x = 0; x < CAVE_W; ++x)
            tileData[y * CAVE_W + x] =
                (x == 0 || y == 0 || x == CAVE_W - 1 || y == CAVE_H - 1) ? 5 : 1;

    Cave::Map map(&game);
    map.load();
    {
        auto p = game.getCaveProperties();
        map.generateMap(&p, tileData);
    }
    map.setEditorMode();

    HUD::Editor::Panel editorPanel(this);
    editorPanel.load();

    HUD::Editor::Toolbar toolbar(this);

    const sf::Vector2f viewSize   = sf::Vector2f(MAP_W, MAP_H);
    sf::Vector2f caveBounds = sf::Vector2f(CAVE_W * 32.f, CAVE_H * 32.f);
    Camera caveCamera(viewSize, sf::Vector2f(viewSize.x / 2.f, viewSize.y / 2.f), caveBounds);

    // Cave preview post-FX (water / nebula waves), same path as the game.
    sf::RenderTexture caveSceneRt(sf::Vector2u(static_cast<unsigned>(MAP_W), static_cast<unsigned>(MAP_H)));
    caveSceneRt.setSmooth(false);
    sf::RenderTexture waterMaskRt(sf::Vector2u(static_cast<unsigned>(MAP_W), static_cast<unsigned>(MAP_H)));
    waterMaskRt.setSmooth(false);
    sf::RenderTexture nebulaMaskRt(sf::Vector2u(static_cast<unsigned>(MAP_W), static_cast<unsigned>(MAP_H)));
    nebulaMaskRt.setSmooth(false);
    sf::RenderTexture elixirMaskRt(sf::Vector2u(static_cast<unsigned>(MAP_W), static_cast<unsigned>(MAP_H)));
    elixirMaskRt.setSmooth(false);
    sf::RenderTexture waterFxRt(sf::Vector2u(static_cast<unsigned>(MAP_W), static_cast<unsigned>(MAP_H)));
    waterFxRt.setSmooth(false);

    sf::Shader waterWaveShader;
    bool waterWaveOk = waterWaveShader.loadFromFile(
        "./assets/shaders/water_wave.frag", sf::Shader::Type::Fragment);
    if (waterWaveOk) {
        waterWaveShader.setUniform("time", 0.f);
        waterWaveShader.setUniform("blendColor", sf::Glsl::Vec3(
            74.f / 255.f, 127.f / 255.f, 160.f / 255.f));
        waterWaveShader.setUniform("tint", sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f });
        waterWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ 0.f, 0.f });
        waterWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        waterWaveShader.setUniform("rtSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
    }

    sf::Shader nebulaWaveShader;
    bool nebulaWaveOk = nebulaWaveShader.loadFromFile(
        "./assets/shaders/nebula_wave.frag", sf::Shader::Type::Fragment);
    if (nebulaWaveOk) {
        nebulaWaveShader.setUniform("time", 0.f);
        nebulaWaveShader.setUniform("tint", sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f });
        nebulaWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ 0.f, 0.f });
        nebulaWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        nebulaWaveShader.setUniform("rtSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
    }

    sf::Shader elixirWaveShader;
    bool elixirWaveOk = elixirWaveShader.loadFromFile(
        "./assets/shaders/elixir_wave.frag", sf::Shader::Type::Fragment);
    if (elixirWaveOk) {
        elixirWaveShader.setUniform("time", 0.f);
        elixirWaveShader.setUniform("tint", sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f });
        elixirWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ 0.f, 0.f });
        elixirWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        elixirWaveShader.setUniform("rtSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
    }

    sf::Shader agentWaveShader;
    bool agentWaveOk = agentWaveShader.loadFromFile(
        "./assets/shaders/agent_wave.frag", sf::Shader::Type::Fragment);
    if (agentWaveOk) {
        agentWaveShader.setUniform("time", 0.f);
        agentWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ 0.f, 0.f });
        agentWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        agentWaveShader.setUniform("rtSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        agentWaveShader.setUniform("centerCount", 0);
        for (int i = 0; i < Cave::Entity::Agent::WAVE_CENTER_CAP; ++i) {
            agentWaveShader.setUniform(
                ("center" + std::to_string(i)).c_str(),
                sf::Glsl::Vec2{ 0.f, 0.f });
        }
    }

    auto bindAgentWaveCenters = [&](sf::Shader& shader, int offset) {
        const auto& centers = map.agentWaveCenters();
        const int total = static_cast<int>(centers.size());
        const int n = std::clamp(total - offset, 0, Cave::Entity::Agent::WAVE_CENTER_CAP);
        shader.setUniform("centerCount", n);
        for (int i = 0; i < Cave::Entity::Agent::WAVE_CENTER_CAP; ++i) {
            const sf::Vector2f c = (i < n)
                ? centers[static_cast<size_t>(offset + i)]
                : sf::Vector2f{ 0.f, 0.f };
            shader.setUniform(
                ("center" + std::to_string(i)).c_str(),
                sf::Glsl::Vec2{ c.x, c.y });
        }
    };

    sf::Shader sentinelWaveShader;
    bool sentinelWaveOk = sentinelWaveShader.loadFromFile(
        "./assets/shaders/sentinel_wave.frag", sf::Shader::Type::Fragment);
    if (sentinelWaveOk) {
        sentinelWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ 0.f, 0.f });
        sentinelWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        sentinelWaveShader.setUniform("rtSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        sentinelWaveShader.setUniform("centerCount", 0);
        for (int i = 0; i < Cave::Entity::Sentinel::WAVE_CENTER_CAP; ++i) {
            sentinelWaveShader.setUniform(
                ("center" + std::to_string(i)).c_str(), sf::Glsl::Vec2{ 0.f, 0.f });
            sentinelWaveShader.setUniform(
                ("age" + std::to_string(i)).c_str(), 0.f);
        }
    }

    auto bindSentinelWaves = [&](sf::Shader& shader, int offset) {
        const auto& waves = map.sentinelWaveFx();
        const int total = static_cast<int>(waves.size());
        const int n = std::clamp(total - offset, 0, Cave::Entity::Sentinel::WAVE_CENTER_CAP);
        shader.setUniform("centerCount", n);
        for (int i = 0; i < Cave::Entity::Sentinel::WAVE_CENTER_CAP; ++i) {
            if (i < n) {
                const auto& w = waves[static_cast<size_t>(offset + i)];
                shader.setUniform(("center" + std::to_string(i)).c_str(),
                    sf::Glsl::Vec2{ w.origin.x, w.origin.y });
                shader.setUniform(("age" + std::to_string(i)).c_str(), w.age);
            }
            else {
                shader.setUniform(("center" + std::to_string(i)).c_str(),
                    sf::Glsl::Vec2{ 0.f, 0.f });
                shader.setUniform(("age" + std::to_string(i)).c_str(), 0.f);
            }
        }
    };

    sf::Shader zohalBoulderWaveShader;
    bool zohalBoulderWaveOk = zohalBoulderWaveShader.loadFromFile(
        "./assets/shaders/zohal_boulder_wave.frag", sf::Shader::Type::Fragment);
    if (zohalBoulderWaveOk) {
        zohalBoulderWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ 0.f, 0.f });
        zohalBoulderWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        zohalBoulderWaveShader.setUniform("rtSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        zohalBoulderWaveShader.setUniform("centerCount", 0);
        for (int i = 0; i < Cave::Entity::Boulder::WAVE_CENTER_CAP; ++i) {
            zohalBoulderWaveShader.setUniform(
                ("center" + std::to_string(i)).c_str(), sf::Glsl::Vec2{ 0.f, 0.f });
            zohalBoulderWaveShader.setUniform(
                ("age" + std::to_string(i)).c_str(), 0.f);
            zohalBoulderWaveShader.setUniform(
                ("mode" + std::to_string(i)).c_str(), 0.f);
        }
    }

    auto bindCenterTileWaves = [&](sf::Shader& shader,
        const std::vector<Cave::Map::ZohalBoulderWaveFx>& waves, int offset) {
        const int total = static_cast<int>(waves.size());
        const int n = std::clamp(total - offset, 0, Cave::Entity::Boulder::WAVE_CENTER_CAP);
        shader.setUniform("centerCount", n);
        for (int i = 0; i < Cave::Entity::Boulder::WAVE_CENTER_CAP; ++i) {
            if (i < n) {
                const auto& w = waves[static_cast<size_t>(offset + i)];
                shader.setUniform(("center" + std::to_string(i)).c_str(),
                    sf::Glsl::Vec2{ w.origin.x, w.origin.y });
                shader.setUniform(("age" + std::to_string(i)).c_str(), w.age);
                shader.setUniform(("mode" + std::to_string(i)).c_str(),
                    static_cast<float>(w.mode));
            }
            else {
                shader.setUniform(("center" + std::to_string(i)).c_str(),
                    sf::Glsl::Vec2{ 0.f, 0.f });
                shader.setUniform(("age" + std::to_string(i)).c_str(), 0.f);
                shader.setUniform(("mode" + std::to_string(i)).c_str(), 0.f);
            }
        }
    };

    sf::Shader puppeteerWaveShader;
    bool puppeteerWaveOk = puppeteerWaveShader.loadFromFile(
        "./assets/shaders/puppeteer_wave.frag", sf::Shader::Type::Fragment);
    if (puppeteerWaveOk) {
        puppeteerWaveShader.setUniform("time", 0.f);
        puppeteerWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ 0.f, 0.f });
        puppeteerWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        puppeteerWaveShader.setUniform("rtSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        puppeteerWaveShader.setUniform("centerCount", 0);
        for (int i = 0; i < Cave::Entity::Puppeteer::WAVE_CENTER_CAP; ++i) {
            puppeteerWaveShader.setUniform(
                ("center" + std::to_string(i)).c_str(),
                sf::Glsl::Vec2{ 0.f, 0.f });
        }
    }

    auto bindPuppeteerWaveCenters = [&](sf::Shader& shader, int offset) {
        const auto& centers = map.puppeteerWaveCenters();
        const int total = static_cast<int>(centers.size());
        const int n = std::clamp(total - offset, 0, Cave::Entity::Puppeteer::WAVE_CENTER_CAP);
        shader.setUniform("centerCount", n);
        for (int i = 0; i < Cave::Entity::Puppeteer::WAVE_CENTER_CAP; ++i) {
            const sf::Vector2f c = (i < n)
                ? centers[static_cast<size_t>(offset + i)]
                : sf::Vector2f{ 0.f, 0.f };
            shader.setUniform(
                ("center" + std::to_string(i)).c_str(),
                sf::Glsl::Vec2{ c.x, c.y });
        }
    };

    sf::Shader quasarBeamWaveShader;
    bool quasarBeamWaveOk = quasarBeamWaveShader.loadFromFile(
        "./assets/shaders/quasar_beam_wave.frag", sf::Shader::Type::Fragment);
    if (quasarBeamWaveOk) {
        quasarBeamWaveShader.setUniform("time", 0.f);
        quasarBeamWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ 0.f, 0.f });
        quasarBeamWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        quasarBeamWaveShader.setUniform("rtSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        quasarBeamWaveShader.setUniform("beamCount", 0);
        for (int i = 0; i < Cave::Entity::Quasar::WAVE_BEAM_CAP; ++i) {
            quasarBeamWaveShader.setUniform(
                ("origin" + std::to_string(i)).c_str(), sf::Glsl::Vec2{ 0.f, 0.f });
            quasarBeamWaveShader.setUniform(
                ("dir" + std::to_string(i)).c_str(), sf::Glsl::Vec2{ 0.f, 0.f });
            quasarBeamWaveShader.setUniform(
                ("len" + std::to_string(i)).c_str(), 0.f);
        }
    }

    auto bindQuasarBeamWaves = [&](sf::Shader& shader, int offset) {
        const auto& waves = map.quasarBeamWaves();
        const int total = static_cast<int>(waves.size());
        const int n = std::clamp(total - offset, 0, Cave::Entity::Quasar::WAVE_BEAM_CAP);
        shader.setUniform("beamCount", n);
        for (int i = 0; i < Cave::Entity::Quasar::WAVE_BEAM_CAP; ++i) {
            if (i < n) {
                const auto& w = waves[static_cast<size_t>(offset + i)];
                shader.setUniform(("origin" + std::to_string(i)).c_str(),
                    sf::Glsl::Vec2{ w.origin.x, w.origin.y });
                shader.setUniform(("dir" + std::to_string(i)).c_str(),
                    sf::Glsl::Vec2{ w.dir.x, w.dir.y });
                shader.setUniform(("len" + std::to_string(i)).c_str(), w.length);
            }
            else {
                shader.setUniform(("origin" + std::to_string(i)).c_str(),
                    sf::Glsl::Vec2{ 0.f, 0.f });
                shader.setUniform(("dir" + std::to_string(i)).c_str(),
                    sf::Glsl::Vec2{ 0.f, 0.f });
                shader.setUniform(("len" + std::to_string(i)).c_str(), 0.f);
            }
        }
    };

    sf::Shader caveFilterShader;
    bool caveFilterOk = caveFilterShader.loadFromFile(
        "./assets/shaders/cave_filter.frag", sf::Shader::Type::Fragment);
    if (caveFilterOk) {
        caveFilterShader.setUniform("mode", 0.f);
        caveFilterShader.setUniform("intensity", 1.f);
        caveFilterShader.setUniform("time", 0.f);
        caveFilterShader.setUniform("textureSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        caveFilterShader.setUniform("viewCenter", sf::Glsl::Vec2{ 0.f, 0.f });
        caveFilterShader.setUniform("viewSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
        caveFilterShader.setUniform("pixelBlock", 1.f);
    }

    auto blitCavePreview = [&](sf::RenderTarget& target) {
        const sf::View worldView = caveCamera.view();
        caveSceneRt.setView(worldView);
        caveSceneRt.clear(sf::Color(20, 20, 20));
        caveSceneRt.draw(map, shaderManager.currentShader());
        if (map.hasLoadingOverlays())
            map.drawLoadingOverlays(caveSceneRt);
        caveSceneRt.display();

        // Track which RT holds the latest cave image so post-FX never samples itself.
        bool fromScene = true;
        const sf::Texture* caveTex = &caveSceneRt.getTexture();
        const sf::View screenView(sf::FloatRect(
            { 0.f, 0.f }, { MAP_W, MAP_H }));

        if (nebulaWaveOk && map.hasNebulaWaveFx()) {
            nebulaMaskRt.setView(worldView);
            nebulaMaskRt.clear(sf::Color::Black);
            map.drawNebulaMask(nebulaMaskRt);
            nebulaMaskRt.display();

            const sf::Vector2f c = caveCamera.getCenter();
            const sf::Vector2f s = caveCamera.getSize();
            nebulaWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
            nebulaWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
            {
                const bool fixed = game.getGameOptions().fixedColours;
                nebulaWaveShader.setUniform("tint", fixed
                    ? sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f }
                    : sf::Glsl::Vec3{
                        static_cast<float>(std::clamp(game.getHue(), 0, 200)) / 200.f,
                        static_cast<float>(std::clamp(game.getSat(), 0, 200)) / 200.f,
                        static_cast<float>(std::clamp(game.getLum(), 0, 200)) / 200.f,
                    });
            }
            nebulaWaveShader.setUniform("time", static_cast<float>(globalCounter) * 0.14f);
            nebulaWaveShader.setUniform("nebulaMask", nebulaMaskRt.getTexture());

            sf::RenderTexture& destRt = fromScene ? waterFxRt : caveSceneRt;
            destRt.setView(screenView);
            destRt.clear(sf::Color::Black);
            destRt.draw(sf::Sprite(*caveTex), &nebulaWaveShader);
            destRt.display();
            caveTex = &destRt.getTexture();
            fromScene = !fromScene;
        }

        // Elixir before water so waterlogged Souls keep water tint/effects on top.
        if (elixirWaveOk && map.hasElixirWaveFx()) {
            elixirMaskRt.setView(worldView);
            elixirMaskRt.clear(sf::Color::Black);
            map.drawElixirMask(elixirMaskRt);
            elixirMaskRt.display();

            const sf::Vector2f c = caveCamera.getCenter();
            const sf::Vector2f s = caveCamera.getSize();
            elixirWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
            elixirWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
            {
                const bool fixed = game.getGameOptions().fixedColours;
                elixirWaveShader.setUniform("tint", fixed
                    ? sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f }
                    : sf::Glsl::Vec3{
                        static_cast<float>(std::clamp(game.getHue(), 0, 200)) / 200.f,
                        static_cast<float>(std::clamp(game.getSat(), 0, 200)) / 200.f,
                        static_cast<float>(std::clamp(game.getLum(), 0, 200)) / 200.f,
                    });
            }
            elixirWaveShader.setUniform("time", static_cast<float>(globalCounter) * 0.14f);
            elixirWaveShader.setUniform("elixirMask", elixirMaskRt.getTexture());

            sf::RenderTexture& destRt = fromScene ? waterFxRt : caveSceneRt;
            destRt.setView(screenView);
            destRt.clear(sf::Color::Black);
            destRt.draw(sf::Sprite(*caveTex), &elixirWaveShader);
            destRt.display();
            caveTex = &destRt.getTexture();
            fromScene = !fromScene;
        }

        if (waterWaveOk && map.hasLiquidWaveFx()) {
            waterMaskRt.setView(worldView);
            waterMaskRt.clear(sf::Color::Black);
            map.drawWaterMask(waterMaskRt);
            map.drawLavaMask(waterMaskRt);
            waterMaskRt.display();

            const sf::Vector2f c = caveCamera.getCenter();
            const sf::Vector2f s = caveCamera.getSize();
            waterWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
            waterWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
            {
                const bool fixed = game.getGameOptions().fixedColours;
                waterWaveShader.setUniform("tint", fixed
                    ? sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f }
                    : sf::Glsl::Vec3{
                        static_cast<float>(std::clamp(game.getHue(), 0, 200)) / 200.f,
                        static_cast<float>(std::clamp(game.getSat(), 0, 200)) / 200.f,
                        static_cast<float>(std::clamp(game.getLum(), 0, 200)) / 200.f,
                    });
            }
            waterWaveShader.setUniform("time", static_cast<float>(globalCounter) * 0.14f);
            waterWaveShader.setUniform("waterMask", waterMaskRt.getTexture());

            sf::RenderTexture& destRt = fromScene ? waterFxRt : caveSceneRt;
            destRt.setView(screenView);
            destRt.clear(sf::Color::Black);
            destRt.draw(sf::Sprite(*caveTex), &waterWaveShader);
            destRt.display();
            caveTex = &destRt.getTexture();
            fromScene = !fromScene;
        }

        if (agentWaveOk && map.hasAgentWaveFx()) {
            const sf::Vector2f c = caveCamera.getCenter();
            const sf::Vector2f s = caveCamera.getSize();
            agentWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
            agentWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
            agentWaveShader.setUniform("time", static_cast<float>(globalCounter) * 0.14f);

            const int centerTotal = static_cast<int>(map.agentWaveCenters().size());
            for (int offset = 0; offset < centerTotal;
                offset += Cave::Entity::Agent::WAVE_CENTER_CAP) {
                bindAgentWaveCenters(agentWaveShader, offset);
                // Always draw into the other RT ? never sample a RT into itself.
                sf::RenderTexture& destRt = fromScene ? waterFxRt : caveSceneRt;
                destRt.setView(screenView);
                destRt.clear(sf::Color::Black);
                destRt.draw(sf::Sprite(*caveTex), &agentWaveShader);
                destRt.display();
                caveTex = &destRt.getTexture();
                fromScene = !fromScene;
            }
        }

        if (sentinelWaveOk && map.hasSentinelWaveFx()) {
            const sf::Vector2f c = caveCamera.getCenter();
            const sf::Vector2f s = caveCamera.getSize();
            sentinelWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
            sentinelWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });

            const int waveTotal = static_cast<int>(map.sentinelWaveFx().size());
            for (int offset = 0; offset < waveTotal;
                offset += Cave::Entity::Sentinel::WAVE_CENTER_CAP) {
                bindSentinelWaves(sentinelWaveShader, offset);
                sf::RenderTexture& destRt = fromScene ? waterFxRt : caveSceneRt;
                destRt.setView(screenView);
                destRt.clear(sf::Color::Black);
                destRt.draw(sf::Sprite(*caveTex), &sentinelWaveShader);
                destRt.display();
                caveTex = &destRt.getTexture();
                fromScene = !fromScene;
            }
        }

        if (zohalBoulderWaveOk
            && (map.hasZohalBoulderWaveFx() || map.hasSoulSuckWaveFx())) {
            const sf::Vector2f c = caveCamera.getCenter();
            const sf::Vector2f s = caveCamera.getSize();
            zohalBoulderWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
            zohalBoulderWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });

            std::vector<Cave::Map::ZohalBoulderWaveFx> centerWaves = map.zohalBoulderWaveFx();
            const auto& soulWaves = map.soulSuckWaveFx();
            centerWaves.insert(centerWaves.end(), soulWaves.begin(), soulWaves.end());

            const int waveTotal = static_cast<int>(centerWaves.size());
            for (int offset = 0; offset < waveTotal;
                offset += Cave::Entity::Boulder::WAVE_CENTER_CAP) {
                bindCenterTileWaves(zohalBoulderWaveShader, centerWaves, offset);
                sf::RenderTexture& destRt = fromScene ? waterFxRt : caveSceneRt;
                destRt.setView(screenView);
                destRt.clear(sf::Color::Black);
                destRt.draw(sf::Sprite(*caveTex), &zohalBoulderWaveShader);
                destRt.display();
                caveTex = &destRt.getTexture();
                fromScene = !fromScene;
            }
        }

        if (puppeteerWaveOk && map.hasPuppeteerWaveFx()) {
            const sf::Vector2f c = caveCamera.getCenter();
            const sf::Vector2f s = caveCamera.getSize();
            puppeteerWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
            puppeteerWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
            puppeteerWaveShader.setUniform("time", static_cast<float>(globalCounter) * 0.14f);

            const int centerTotal = static_cast<int>(map.puppeteerWaveCenters().size());
            for (int offset = 0; offset < centerTotal;
                offset += Cave::Entity::Puppeteer::WAVE_CENTER_CAP) {
                bindPuppeteerWaveCenters(puppeteerWaveShader, offset);
                sf::RenderTexture& destRt = fromScene ? waterFxRt : caveSceneRt;
                destRt.setView(screenView);
                destRt.clear(sf::Color::Black);
                destRt.draw(sf::Sprite(*caveTex), &puppeteerWaveShader);
                destRt.display();
                caveTex = &destRt.getTexture();
                fromScene = !fromScene;
            }
        }

        if (quasarBeamWaveOk && map.hasQuasarBeamWaveFx()) {
            const sf::Vector2f c = caveCamera.getCenter();
            const sf::Vector2f s = caveCamera.getSize();
            quasarBeamWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
            quasarBeamWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
            quasarBeamWaveShader.setUniform("time", static_cast<float>(globalCounter) * 0.14f);

            const int beamTotal = static_cast<int>(map.quasarBeamWaves().size());
            for (int offset = 0; offset < beamTotal;
                offset += Cave::Entity::Quasar::WAVE_BEAM_CAP) {
                bindQuasarBeamWaves(quasarBeamWaveShader, offset);
                sf::RenderTexture& destRt = fromScene ? waterFxRt : caveSceneRt;
                destRt.setView(screenView);
                destRt.clear(sf::Color::Black);
                destRt.draw(sf::Sprite(*caveTex), &quasarBeamWaveShader);
                destRt.display();
                caveTex = &destRt.getTexture();
                fromScene = !fromScene;
            }
        }

        // Surface elixir above distort waves, then elixir color-wave only.
        if (map.hasElixirSurfaceOverlays()) {
            sf::RenderTexture& holdRt = fromScene ? caveSceneRt : waterFxRt;
            holdRt.setView(worldView);
            map.drawElixirSurfaceOverlays(holdRt, shaderManager.currentShader());
            holdRt.display();
            caveTex = &holdRt.getTexture();

            if (elixirWaveOk) {
                elixirMaskRt.setView(worldView);
                elixirMaskRt.clear(sf::Color::Black);
                map.drawElixirSurfaceMask(elixirMaskRt);
                elixirMaskRt.display();

                const sf::Vector2f c = caveCamera.getCenter();
                const sf::Vector2f s = caveCamera.getSize();
                elixirWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
                elixirWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
                {
                    const bool fixed = game.getGameOptions().fixedColours;
                    elixirWaveShader.setUniform("tint", fixed
                        ? sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f }
                        : sf::Glsl::Vec3{
                            static_cast<float>(std::clamp(game.getHue(), 0, 200)) / 200.f,
                            static_cast<float>(std::clamp(game.getSat(), 0, 200)) / 200.f,
                            static_cast<float>(std::clamp(game.getLum(), 0, 200)) / 200.f,
                        });
                }
                elixirWaveShader.setUniform("time", static_cast<float>(globalCounter) * 0.14f);
                elixirWaveShader.setUniform("elixirMask", elixirMaskRt.getTexture());

                sf::RenderTexture& destRt = fromScene ? waterFxRt : caveSceneRt;
                destRt.setView(screenView);
                destRt.clear(sf::Color::Black);
                destRt.draw(sf::Sprite(*caveTex), &elixirWaveShader);
                destRt.display();
                caveTex = &destRt.getTexture();
                fromScene = !fromScene;
            }
        }

        // Cave post filter on the map preview only (no toolbar / panel UI).
        {
            const uint32_t filterMode = game.getFilterEffect();
            if (caveFilterOk
                && filterMode != static_cast<uint32_t>(Cave::FilterEffect::None)
                && filterMode <= static_cast<uint32_t>(Cave::FilterEffect::Kuwahara)) {
                caveFilterShader.setUniform("mode", static_cast<float>(filterMode));
                caveFilterShader.setUniform("intensity",
                    static_cast<float>(std::clamp(game.getFilterIntensity(), 0u, 100u)) / 100.f);
                caveFilterShader.setUniform("time", static_cast<float>(globalCounter) * 0.14f);
                caveFilterShader.setUniform("textureSize", sf::Glsl::Vec2{ MAP_W, MAP_H });
                caveFilterShader.setUniform("pixelBlock",
                    static_cast<float>(Cave::pixelationBlockSize(game.getFilterIntensity())));
                {
                    const sf::Vector2f c = caveCamera.getCenter();
                    const sf::Vector2f s = caveCamera.getSize();
                    caveFilterShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
                    caveFilterShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
                }
                caveFilterShader.setUniform("texture", sf::Shader::CurrentTexture);
                sf::RenderTexture& destRt = fromScene ? waterFxRt : caveSceneRt;
                destRt.setView(screenView);
                destRt.clear(sf::Color::Black);
                {
                    sf::RenderStates filterStates;
                    filterStates.shader = &caveFilterShader;
                    filterStates.blendMode = sf::BlendNone;
                    destRt.draw(sf::Sprite(*caveTex), filterStates);
                }
                destRt.display();
                caveTex = &destRt.getTexture();
                fromScene = !fromScene;
            }
        }

        sf::Sprite caveSpr(*caveTex);
        caveSpr.setPosition({ 0.f, TOOLBAR_H });
        const sf::View prev = target.getView();
        target.setView(target.getDefaultView());
        target.draw(caveSpr);
        target.setView(prev);
    };

    auto applyCaveZoom = [&](float newZoom, const sf::Vector2f* keepWorld) {
        newZoom = std::clamp(newZoom, 0.25f, 4.f);
        const sf::Vector2f oldSize = caveCamera.getSize();
        const sf::Vector2f oldCenter = caveCamera.getCenter();
        m_viewZoom = newZoom;
        m_smallBlocks = (m_viewZoom < 0.75f);
        const sf::Vector2f newSize = { MAP_W / m_viewZoom, MAP_H / m_viewZoom };
        caveCamera.setSize(newSize);
        if (keepWorld && oldSize.x > 0.f && oldSize.y > 0.f) {
            sf::Vector2f newCenter;
            newCenter.x = keepWorld->x - (keepWorld->x - oldCenter.x) * (newSize.x / oldSize.x);
            newCenter.y = keepWorld->y - (keepWorld->y - oldCenter.y) * (newSize.y / oldSize.y);
            caveCamera.setCentre(newCenter);
        }
    };

    // Call after any generateMap that may change cave dimensions
    auto syncCaveBounds = [&]() {
        auto cp = game.getCaveProperties();
        caveBounds = sf::Vector2f(cp.width * 32.f, cp.height * 32.f);
        caveCamera.setBounds(caveBounds);
        caveCamera.setCentre(caveCamera.getCenter()); // force re-clamp to new bounds
    };

    const sf::Vector2f panelViewSize = sf::Vector2f(PANEL_W, PANEL_SCREEN_H);
    Camera panelCamera(panelViewSize, sf::Vector2f(PANEL_W / 2.f, PANEL_SCREEN_H / 2.f),
                       sf::Vector2f(PANEL_W, PANEL_SCREEN_H));

    sf::Texture sbTex;
    (void)sbTex.loadFromFile("./assets/textures/Editor/scroll_bar.png");

    const sf::IntRect sbRectArrUp   ({0,  0},  {16, 16});
    const sf::IntRect sbRectArrDown ({0,  16}, {16, 16});
    const sf::IntRect sbRectThumb   ({0,  32}, {16, 16});
    const sf::IntRect sbRectArrLeft ({16, 0},  {16, 16});
    const sf::IntRect sbRectArrRight({16, 16}, {16, 16});
    const sf::IntRect sbRectBg      ({16, 32}, {16, 16});

    sf::Sprite vsbArrUp   (sbTex, sbRectArrUp);    vsbArrUp   .setPosition({VSB_X, TOOLBAR_H});
    sf::Sprite vsbArrDown (sbTex, sbRectArrDown);   vsbArrDown .setPosition({VSB_X, TOOLBAR_H + MAP_H - SB_THICK});
    sf::Sprite hsbArrLeft (sbTex, sbRectArrLeft);   hsbArrLeft .setPosition({0.f,              HSB_Y});
    sf::Sprite hsbArrRight(sbTex, sbRectArrRight);  hsbArrRight.setPosition({MAP_W - SB_THICK, HSB_Y});

    sf::Sprite vsbThumb(sbTex, sbRectThumb);
    sf::Sprite hsbThumb(sbTex, sbRectThumb);

    sf::Sprite sbBgTile(sbTex, sbRectBg);

    sf::RectangleShape sbCorner(sf::Vector2f(SB_THICK, SB_THICK));
    sbCorner.setFillColor(sf::Color(212, 208, 200));
    sbCorner.setPosition(sf::Vector2f(VSB_X, HSB_Y));

    sf::RectangleShape vsbTrack(sf::Vector2f(SB_THICK, VSB_EFF_H));
    vsbTrack.setPosition(sf::Vector2f(VSB_X, VSB_EFF_Y));
    sf::RectangleShape hsbTrack(sf::Vector2f(HSB_EFF_W, SB_THICK));
    hsbTrack.setPosition(sf::Vector2f(HSB_EFF_X, HSB_Y));

    Cave::File   loadedFile;
    int          currentCaveIndex = 0;
    m_activeFile = &loadedFile;
    m_activeCaveIndex = &currentCaveIndex;

    // Seed loadedFile with the initial blank cave so insert/delete always have an entry
    {
        Cave::Data initialCave;
        initialCave.properties = game.getCaveProperties();
        initialCave.tileData.resize(map.caveEntities.size());
        for (size_t i = 0; i < map.caveEntities.size(); ++i)
            initialCave.tileData[i] = entityToTile(map.caveEntities[i]);
        loadedFile.caves.push_back(std::move(initialCave));
    }

    auto updateTitle = [&]()
    {
        int current = currentCaveIndex + 1;
        int total   = loadedFile.caves.empty() ? 1 : (int)loadedFile.caves.size();

        std::string filename = "Untitled";
        if (!m_savedFilePath.empty())
        {
            size_t sep = m_savedFilePath.find_last_of("\\/");
            filename = (sep != std::string::npos) ? m_savedFilePath.substr(sep + 1) : m_savedFilePath;
        }

        char buf[256];
        if (!loadedFile.caves.empty() && !loadedFile.caves[currentCaveIndex].name.empty())
        {
            std::snprintf(buf, sizeof(buf), "Builder (Level %03d/%03d - %s) - %s",
                current, total, loadedFile.caves[currentCaveIndex].name.c_str(), filename.c_str());
        }
        else
        {
            std::snprintf(buf, sizeof(buf), "Builder (Level %03d/%03d) - %s", current, total, filename.c_str());
        }
        window.setTitle(buf);
    };
    updateTitle();
    Cave::Properties originalProps = game.getCaveProperties();
    int          lastPlacedX      = -1, lastPlacedY = -1;
    bool         panning           = false;
    bool         rightPanCandidate = false;
    bool         rightDidPan       = false;
    sf::Vector2i rightPressPos;

    bool         fillDragging      = false;
    bool         selectDragging    = false;
    sf::Vector2i fillStartTile     = { 0, 0 };
    sf::Vector2i fillCurrentTile   = { 0, 0 };
    sf::Vector2f fillStartWorld    = { 0.f, 0.f };
    sf::Vector2f fillCurrentWorld  = { 0.f, 0.f };

    // Returns all tile positions along a Bresenham line from a to b (inclusive).
    auto bresenham = [](sf::Vector2i a, sf::Vector2i b) {
        std::vector<sf::Vector2i> pts;
        int dx = std::abs(b.x - a.x), dy = std::abs(b.y - a.y);
        int sx = (a.x < b.x) ? 1 : -1, sy = (a.y < b.y) ? 1 : -1;
        int err = dx - dy;
        for (;;) {
            pts.push_back(a);
            if (a == b) break;
            int e2 = 2 * err;
            if (e2 > -dy) { err -= dy; a.x += sx; }
            if (e2 <  dx) { err += dx; a.y += sy; }
        }
        return pts;
    };

    sf::RectangleShape fillPreview;
    fillPreview.setFillColor(sf::Color::Transparent);
    fillPreview.setOutlineColor(sf::Color::Yellow);
    fillPreview.setOutlineThickness(2.f);
    sf::Vector2i lastPanPos;
    int          arrowCooldown    = 0;
    bool         vsbDragging      = false;
    bool         hsbDragging      = false;
    bool         minimapDragging  = false;
    bool         openTilePicker   = false;
    bool         openWellProps    = false;
    bool         openPortalProps  = false;
    bool         openQuestoProps  = false;
    bool         openSingerPicker = false;
    bool         openSingerBlockProps = false;
    bool         openSingerBandProps = false;
    bool         openPegulPicker  = false;
    bool         openFusionPicker = false;
    bool         openPyrozoPicker = false;
    bool         openAngelPicker  = false;
    bool         openSoulPicker   = false;
    bool         openJimlinPicker = false;
    bool         openGatePicker   = false;
    bool         openJimlinBlockPicker = false;
    bool         openJimlinShipPicker = false;
    bool         openCosmicPicker = false;
    bool         openGenomProps   = false;
    bool         openFishProps    = false;
    bool         openPetProps     = false;
    bool         openHiveMatriarchPicker = false;
    bool         openHiveWallPicker = false;
    bool         openMossPicker = false;
    bool         openSandPicker = false;
    bool         probeUndoSaved = false;
    int          wellPropsIndex   = -1;
    int          paletteTipSlotX  = -1;
    int          paletteTipSlotY  = -1;
    sf::Clock    paletteTipHoverClock;
    ImVec2       tilePickerPos    = { 0.f, 0.f };
    float        vsbDragStartY    = 0.f;
    float        hsbDragStartX    = 0.f;
    float        vsbDragStartCamY = 0.f;
    float        hsbDragStartCamX = 0.f;

    maximizeHidden();

    bool startupShown = false;

    while (window.isOpen())
    {
        if (m_suppressEditorMouseUntilRelease
            && !sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)
            && !sf::Mouse::isButtonPressed(sf::Mouse::Button::Right))
            m_suppressEditorMouseUntilRelease = false;

        m_viewZoom = std::clamp(m_viewZoom, 0.25f, 4.f);
        {
            const sf::Vector2f camSize = { MAP_W / m_viewZoom, MAP_H / m_viewZoom };
            if (caveCamera.getSize() != camSize)
                caveCamera.setSize(camSize);
        }
        const sf::Vector2f camSize = caveCamera.getSize();
        const float camMinX = camSize.x / 2.f;
        const float camMaxX = caveBounds.x - camSize.x / 2.f;
        const float camMinY = camSize.y / 2.f;
        const float camMaxY = caveBounds.y - camSize.y / 2.f;

        constexpr float vThumbH = SB_THICK;
        constexpr float hThumbW = SB_THICK;

        const float vFrac = (camMaxY > camMinY)
            ? std::clamp((caveCamera.getCenter().y - camMinY) / (camMaxY - camMinY), 0.f, 1.f) : 0.f;
        const float hFrac = (camMaxX > camMinX)
            ? std::clamp((caveCamera.getCenter().x - camMinX) / (camMaxX - camMinX), 0.f, 1.f) : 0.f;

        vsbThumb.setPosition({VSB_X,                                       VSB_EFF_Y + vFrac * (VSB_EFF_H - vThumbH)});
        hsbThumb.setPosition({HSB_EFF_X + hFrac * (HSB_EFF_W - hThumbW),  HSB_Y});

        while (const std::optional event = window.pollEvent())
        {
            ImGui::SFML::ProcessEvent(window, *event);

            if (event->is<sf::Event::Closed>())
                m_doExit = true;

            if (event->is<sf::Event::Resized>())
                window.setView(makeWindowView());

            if (const auto* e = event->getIf<sf::Event::KeyPressed>())
            {
#if defined(_WIN32)
                if (e->code == sf::Keyboard::Key::F11)
                    toggleFullscreen();
#endif
                handleShortcuts(*e, &editorPanel);
            }

            if (window.hasFocus()) if (const auto* e = event->getIf<sf::Event::MouseWheelScrolled>())
            {
                const bool ctrl = sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::LControl)
                    || sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::RControl);
                if (ctrl)
                {
                    if (!imguiBlocksEditorMouse())
                    {
                        const float nextZoom = m_viewZoom * std::pow(1.1f, e->delta);
                        sf::Vector2f vp = windowToVirtual(sf::Mouse::getPosition(window));
                        const bool overCave = vp.x < MAP_W && vp.y >= TOOLBAR_H && vp.y < HSB_Y;
                        if (overCave)
                        {
                            sf::View caveView = caveCamera.view();
                            caveView.setViewport(sf::FloatRect(sf::Vector2f(CAVE_VP_X, CAVE_VP_Y),
                                                               sf::Vector2f(CAVE_VP_W, CAVE_VP_H)));
                            sf::Vector2f world = rt.mapPixelToCoords(sf::Vector2i((int)vp.x, (int)vp.y), caveView);
                            applyCaveZoom(nextZoom, &world);
                        }
                        else
                            applyCaveZoom(nextZoom, nullptr);
                    }
                }
                else if (!imguiBlocksEditorMouse())
                {
                    sf::Vector2f vp = windowToVirtual(sf::Mouse::getPosition(window));
                    if (vp.x >= PANEL_X)
                        editorPanel.handleScroll(e->delta);
                }
            }

            if (window.hasFocus()) if (const auto* e = event->getIf<sf::Event::MouseButtonPressed>())
            {
                if (imguiBlocksEditorMouse() || m_suppressEditorMouseUntilRelease)
                    continue;

                if (e->button == sf::Mouse::Button::Right)
                {
                    sf::Vector2f vp = windowToVirtual(e->position);
                    bool overToolbar = vp.y < (int)TOOLBAR_H;
                    bool overPanel   = vp.x >= PANEL_X;
                    bool overVsb     = vp.x >= VSB_X;
                    bool overHsb     = vp.y >= HSB_Y;
                    if (overPanel)
                    {
                        if (editorPanel.handleRightClick(vp, PANEL_X, TOOLBAR_H))
                        {
                            tilePickerPos = ImVec2((float)e->position.x, (float)e->position.y);
                            // Simulate speed menu consumes the click ? skip palette pickers.
                            if (!m_openSimSpeedMenu)
                            {
                                if (Cave::Entity::isSpaceSlotType(editorPanel.getSelectedType()))
                                    openCosmicPicker = true;
                                else if (Cave::Entity::isFusion(editorPanel.getSelectedType()))
                                    openFusionPicker = true;
                                else if (Cave::Entity::isPyrozoVariant(editorPanel.getSelectedType()))
                                    openPyrozoPicker = true;
                                else if (Cave::Entity::isAngelVariant(editorPanel.getSelectedType()))
                                    openAngelPicker = true;
                                else if (Cave::Entity::isSingerSlotType(editorPanel.getSelectedType()))
                                    openSingerPicker = true;
                                else if (Cave::Entity::isSoulVariant(editorPanel.getSelectedType()))
                                    openSoulPicker = true;
                                else if (editorPanel.getSelectedType() == Cave::Entity::Type::Pet)
                                    openPetProps = true;
                                else if (Cave::Entity::isJimlin(editorPanel.getSelectedType()))
                                    openJimlinPicker = true;
                                else if (Cave::Entity::isGateVariant(editorPanel.getSelectedType()))
                                    openGatePicker = true;
                                else if (Cave::Entity::isJimlinBlockVariant(editorPanel.getSelectedType()))
                                    openJimlinBlockPicker = true;
                                else if (Cave::Entity::isJimlinShipVariant(editorPanel.getSelectedType()))
                                    openJimlinShipPicker = true;
                                else if (editorPanel.getSelectedType() == Cave::Entity::Type::Genom)
                                    openGenomProps = true;
                                else if (editorPanel.getSelectedType() == Cave::Entity::Type::Fish)
                                    openFishProps = true;
                                else if (Cave::Entity::isHiveCreature(editorPanel.getSelectedType()))
                                    openHiveMatriarchPicker = true;
                                else if (Cave::Entity::isHiveBuilding(editorPanel.getSelectedType()))
                                    openHiveWallPicker = true;
                                else if (Cave::Entity::isMossVariant(editorPanel.getSelectedType()))
                                    openMossPicker = true;
                                else if (Cave::Entity::isSandVariant(editorPanel.getSelectedType()))
                                    openSandPicker = true;
                                else
                                    openPegulPicker = true;
                            }
                        }
                    }
                    else if (!overToolbar && !overVsb && !overHsb)
                    {
                        const bool alt = sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::LAlt)
                            || sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::RAlt);
                        if (alt)
                        {
                            // Eyedropper: Alt+RMB picks the tile under the cursor into the palette.
                            sf::View caveView = caveCamera.view();
                            caveView.setViewport(sf::FloatRect(sf::Vector2f(CAVE_VP_X, CAVE_VP_Y),
                                                               sf::Vector2f(CAVE_VP_W, CAVE_VP_H)));
                            sf::Vector2f mw = rt.mapPixelToCoords(sf::Vector2i((int)vp.x, (int)vp.y), caveView);
                            const int tileX = std::clamp((int)mw.x / 32, 0, map.width  - 1);
                            const int tileY = std::clamp((int)mw.y / 32, 0, map.height - 1);
                            editorPanel.pickEntityType(
                                map.caveEntities[tileY * map.width + tileX].getType());
                        }
                        else
                        {
                            // Hold right button to pan the cave view; click-without-drag
                            // still opens context menus on release.
                            rightPanCandidate = true;
                            rightDidPan = false;
                            rightPressPos = e->position;
                            lastPanPos = e->position;
                            panning = true;
                        }
                    }
                }
                if (e->button == sf::Mouse::Button::Left)
                {
                    sf::Vector2f vp = windowToVirtual(e->position);

                    if (vsbThumb.getGlobalBounds().contains(vp))
                    {
                        vsbDragging = true;
                        vsbDragStartY    = vp.y;
                        vsbDragStartCamY = caveCamera.getCenter().y;
                    }
                    else if (hsbThumb.getGlobalBounds().contains(vp))
                    {
                        hsbDragging = true;
                        hsbDragStartX    = vp.x;
                        hsbDragStartCamX = caveCamera.getCenter().x;
                    }
                    else if (vsbTrack.getGlobalBounds().contains(vp))
                    {
                        float frac = std::clamp((vp.y - VSB_EFF_Y - vThumbH * 0.5f) / (VSB_EFF_H - vThumbH), 0.f, 1.f);
                        float ny   = std::round((camMinY + frac * (camMaxY - camMinY)) / 32.f) * 32.f;
                        caveCamera.setCentre({caveCamera.getCenter().x, ny});
                    }
                    else if (hsbTrack.getGlobalBounds().contains(vp))
                    {
                        float frac = std::clamp((vp.x - HSB_EFF_X - hThumbW * 0.5f) / (HSB_EFF_W - hThumbW), 0.f, 1.f);
                        float nx   = std::round((camMinX + frac * (camMaxX - camMinX)) / 32.f) * 32.f;
                        caveCamera.setCentre({nx, caveCamera.getCenter().y});
                    }
                    else if (vsbArrUp  .getGlobalBounds().contains(vp))
                        caveCamera.setCentre({caveCamera.getCenter().x, caveCamera.getCenter().y - 32.f});
                    else if (vsbArrDown.getGlobalBounds().contains(vp))
                        caveCamera.setCentre({caveCamera.getCenter().x, caveCamera.getCenter().y + 32.f});
                    else if (hsbArrLeft .getGlobalBounds().contains(vp))
                        caveCamera.setCentre({caveCamera.getCenter().x - 32.f, caveCamera.getCenter().y});
                    else if (hsbArrRight.getGlobalBounds().contains(vp))
                        caveCamera.setCentre({caveCamera.getCenter().x + 32.f, caveCamera.getCenter().y});
                    else if (vp.x >= PANEL_X)
                    {
                        sf::Vector2f cavePos;
                        if (editorPanel.getMinimapCavePos(vp, PANEL_X, TOOLBAR_H, cavePos))
                        {
                            caveCamera.setCentre(cavePos);
                            minimapDragging = true;
                        }
                        else
                            editorPanel.handleClick(vp, PANEL_X, TOOLBAR_H);
                    }
                    else if (vp.x < VSB_X && vp.y >= TOOLBAR_H && vp.y < HSB_Y)
                    {
                        const bool shiftClick = sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::LShift)
                            || sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::RShift);
                        if (m_simulating && shiftClick)
                        {
                            // Shift+LMB during sim toggles the gate under the cursor.
                            sf::View caveView = caveCamera.view();
                            caveView.setViewport(sf::FloatRect(sf::Vector2f(CAVE_VP_X, CAVE_VP_Y),
                                                               sf::Vector2f(CAVE_VP_W, CAVE_VP_H)));
                            sf::Vector2f mw = rt.mapPixelToCoords(sf::Vector2i((int)vp.x, (int)vp.y), caveView);
                            const int tx = std::clamp((int)mw.x / 32, 0, map.width  - 1);
                            const int ty = std::clamp((int)mw.y / 32, 0, map.height - 1);
                            map.editorOpenGate(ty * map.width + tx);
                        }
                        else
                        {
                        const int fillSel = editorPanel.getFillSelected();
                        const bool selectTool = (fillSel == 3);
                        const bool areaTool =
                            !selectTool &&
                            ((settings.fillMode == Cave::FillMode::Rectangle && fillSel != 0) ||
                             (settings.fillMode != Cave::FillMode::Rectangle && fillSel >= 1));
                        if ((selectTool || areaTool) && !(m_simulating && selectTool))
                        {
                            sf::View caveView = caveCamera.view();
                            caveView.setViewport(sf::FloatRect(sf::Vector2f(CAVE_VP_X, CAVE_VP_Y),
                                                               sf::Vector2f(CAVE_VP_W, CAVE_VP_H)));
                            sf::Vector2f mw = rt.mapPixelToCoords(sf::Vector2i((int)vp.x, (int)vp.y), caveView);
                            if (selectTool)
                            {
                                int tx = std::clamp((int)mw.x / 32, 0, map.width  - 1);
                                int ty = std::clamp((int)mw.y / 32, 0, map.height - 1);
                                selectDragging   = true;
                                fillStartTile    = { tx, ty };
                                fillCurrentTile  = { tx, ty };
                                fillStartWorld   = mw;
                                fillCurrentWorld = mw;
                            }
                            else
                            {
                                int tx = std::clamp((int)mw.x / 32, paintMin(), paintMaxX(map.width));
                                int ty = std::clamp((int)mw.y / 32, paintMin(), paintMaxY(map.height));
                                saveUndoSnapshot(map);
                                fillDragging     = true;
                                fillStartTile    = { tx, ty };
                                fillCurrentTile  = { tx, ty };
                                fillStartWorld   = mw;
                                fillCurrentWorld = mw;
                            }
                        }
                        }
                    }
                }
            }
            if (window.hasFocus()) if (const auto* e = event->getIf<sf::Event::MouseButtonReleased>())
            {
                if (e->button == sf::Mouse::Button::Right)
                {
                    const bool openCaveMenu = rightPanCandidate && !rightDidPan && !m_simulating;
                    panning = false;
                    rightPanCandidate = false;
                    if (openCaveMenu)
                    {
                        sf::Vector2f vp = windowToVirtual(e->position);
                        bool overToolbar = vp.y < (int)TOOLBAR_H;
                        bool overPanel   = vp.x >= PANEL_X;
                        bool overVsb     = vp.x >= VSB_X;
                        bool overHsb     = vp.y >= HSB_Y;
                        if (!overToolbar && !overPanel && !overVsb && !overHsb)
                        {
                            sf::View caveView = caveCamera.view();
                            caveView.setViewport(sf::FloatRect(sf::Vector2f(CAVE_VP_X, CAVE_VP_Y),
                                                               sf::Vector2f(CAVE_VP_W, CAVE_VP_H)));
                            sf::Vector2f mw = rt.mapPixelToCoords(sf::Vector2i((int)vp.x, (int)vp.y), caveView);
                            const int tileX = std::clamp((int)mw.x / 32, 0, map.width  - 1);
                            const int tileY = std::clamp((int)mw.y / 32, 0, map.height - 1);
                            const int tileIndex = tileY * map.width + tileX;
                            const Cave::Entity::Type clicked = map.caveEntities[tileIndex].getType();
                            if (clicked == Cave::Entity::Type::Well)
                            {
                                saveUndoSnapshot(map);
                                wellPropsIndex = tileIndex;
                                openWellProps = true;
                                tilePickerPos = ImVec2((float)e->position.x, (float)e->position.y);
                            }
                            else if (clicked == Cave::Entity::Type::Portal)
                            {
                                saveUndoSnapshot(map);
                                wellPropsIndex = tileIndex;
                                openPortalProps = true;
                                tilePickerPos = ImVec2((float)e->position.x, (float)e->position.y);
                            }
                            else if (clicked == Cave::Entity::Type::Questo)
                            {
                                saveUndoSnapshot(map);
                                wellPropsIndex = tileIndex;
                                openQuestoProps = true;
                                tilePickerPos = ImVec2((float)e->position.x, (float)e->position.y);
                            }
                            else if (clicked == Cave::Entity::Type::SingerBlock)
                            {
                                saveUndoSnapshot(map);
                                wellPropsIndex = tileIndex;
                                openSingerBlockProps = true;
                                tilePickerPos = ImVec2((float)e->position.x, (float)e->position.y);
                            }
                            else if (clicked == Cave::Entity::Type::Singer
                                || clicked == Cave::Entity::Type::SingerDoor)
                            {
                                saveUndoSnapshot(map);
                                wellPropsIndex = tileIndex;
                                openSingerBandProps = true;
                                tilePickerPos = ImVec2((float)e->position.x, (float)e->position.y);
                            }
                            else if (clicked == Cave::Entity::Type::Singularity)
                            {
                                m_doShowCosmicSettings = true;
                            }
                            else
                            {
                                tilePickerPos = ImVec2((float)e->position.x, (float)e->position.y);
                                openTilePicker = true;
                            }
                        }
                    }
                    rightDidPan = false;
                }
                if (e->button == sf::Mouse::Button::Left)
                {
                    vsbDragging = false; hsbDragging = false; minimapDragging = false; editorPanel.handleRelease();

                    if (selectDragging)
                    {
                        selectDragging = false;
                        m_selX0 = std::min(fillStartTile.x, fillCurrentTile.x);
                        m_selY0 = std::min(fillStartTile.y, fillCurrentTile.y);
                        m_selX1 = std::max(fillStartTile.x, fillCurrentTile.x);
                        m_selY1 = std::max(fillStartTile.y, fillCurrentTile.y);
                        m_hasSelection = true;
                    }

                    if (fillDragging)
                    {
                        fillDragging = false;
                        int fillMode = editorPanel.getFillSelected();
                        Cave::Entity::Type type = editorPanel.getSelectedType();
                        if (type == Cave::Entity::Type::StartDoor ||
                            type == Cave::Entity::Type::ExitDoor ||
                            Cave::Entity::isCosmic(type)) break;
                        auto placeSelected = [&](int index) {
                            Cave::Entity::Base e = editorPanel.getSelectedEntity();
                            map.placeEntity(index, e);
                        };

                        if (settings.fillMode == Cave::FillMode::Line && fillMode == 1)
                        {
                            // Rubber-band Bresenham line on release
                            for (auto& pt : bresenham(fillStartTile, fillCurrentTile))
                                placeSelected(pt.y * map.width + pt.x);
                        }
                        else if (settings.fillMode == Cave::FillMode::Line && fillMode == 2)
                        {
                            for (auto& pt : lineFillRight(fillStartTile, fillCurrentTile))
                                placeSelected(pt.y * map.width + pt.x);
                        }
                        else if (settings.fillMode == Cave::FillMode::Ellipse && (fillMode == 1 || fillMode == 2))
                        {
                            int x0 = std::min(fillStartTile.x, fillCurrentTile.x);
                            int x1 = std::max(fillStartTile.x, fillCurrentTile.x);
                            int y0 = std::min(fillStartTile.y, fillCurrentTile.y);
                            int y1 = std::max(fillStartTile.y, fillCurrentTile.y);
                            float cx = (x0 + x1 + 1) * 0.5f;
                            float cy = (y0 + y1 + 1) * 0.5f;
                            float rx = (x1 - x0 + 1) * 0.5f;
                            float ry = (y1 - y0 + 1) * 0.5f;
                            if (rx > 0.f && ry > 0.f)
                            {
                                for (int ty = y0; ty <= y1; ++ty)
                                    for (int tx = x0; tx <= x1; ++tx)
                                    {
                                        float dx = ((tx + 0.5f) - cx) / rx;
                                        float dy = ((ty + 0.5f) - cy) / ry;
                                        float val = dx * dx + dy * dy;
                                        if (fillMode == 2)
                                        {
                                            if (val <= 1.f)
                                                placeSelected(ty * map.width + tx);
                                        }
                                        else
                                        {
                                            if (val > 1.f) continue;
                                            float dxR = ((tx + 1.5f) - cx) / rx;
                                            float dxL = ((tx - 0.5f) - cx) / rx;
                                            float dyD = ((ty + 1.5f) - cy) / ry;
                                            float dyU = ((ty - 0.5f) - cy) / ry;
                                            bool neighbourOut =
                                                dxR * dxR + dy  * dy  > 1.f ||
                                                dxL * dxL + dy  * dy  > 1.f ||
                                                dx  * dx  + dyD * dyD > 1.f ||
                                                dx  * dx  + dyU * dyU > 1.f;
                                            if (neighbourOut)
                                                placeSelected(ty * map.width + tx);
                                        }
                                    }
                            }
                        }
                        else
                        {
                            int x0 = std::min(fillStartTile.x, fillCurrentTile.x);
                            int x1 = std::max(fillStartTile.x, fillCurrentTile.x);
                            int y0 = std::min(fillStartTile.y, fillCurrentTile.y);
                            int y1 = std::max(fillStartTile.y, fillCurrentTile.y);
                            for (int ty = y0; ty <= y1; ++ty)
                                for (int tx = x0; tx <= x1; ++tx)
                                {
                                    bool onBorder = (tx == x0 || tx == x1 || ty == y0 || ty == y1);
                                    if (fillMode == 1 && !onBorder) continue;
                                    placeSelected(ty * map.width + tx);
                                }
                        }
                    }
                }
            }
            if (window.hasFocus()) if (const auto* e = event->getIf<sf::Event::MouseMoved>())
            {
                sf::Vector2f vp = windowToVirtual(e->position);

                if (panning)
                {
                    if (rightPanCandidate && !rightDidPan)
                    {
                        const int dx = e->position.x - rightPressPos.x;
                        const int dy = e->position.y - rightPressPos.y;
                        if (dx * dx + dy * dy >= 16)
                            rightDidPan = true;
                    }
                    if (!rightPanCandidate || rightDidPan)
                    {
                        sf::Vector2f prevVp = windowToVirtual(lastPanPos);
                        const sf::Vector2f size = caveCamera.getSize();
                        const sf::Vector2f worldDelta = {
                            (vp.x - prevVp.x) * (size.x / MAP_W),
                            (vp.y - prevVp.y) * (size.y / MAP_H)
                        };
                        caveCamera.setCentre(caveCamera.getCenter() - worldDelta);
                    }
                    lastPanPos = e->position;
                }
                if (fillDragging || selectDragging)
                {
                    sf::View caveView = caveCamera.view();
                    caveView.setViewport(sf::FloatRect(sf::Vector2f(CAVE_VP_X, CAVE_VP_Y),
                                                       sf::Vector2f(CAVE_VP_W, CAVE_VP_H)));
                    sf::Vector2f mw = rt.mapPixelToCoords(sf::Vector2i((int)vp.x, (int)vp.y), caveView);
                    const int minX = selectDragging ? 0 : paintMin();
                    const int maxX = selectDragging ? map.width  - 1 : paintMaxX(map.width);
                    const int minY = selectDragging ? 0 : paintMin();
                    const int maxY = selectDragging ? map.height - 1 : paintMaxY(map.height);
                    fillCurrentTile  = {
                        std::clamp((int)mw.x / 32, minX, maxX),
                        std::clamp((int)mw.y / 32, minY, maxY)
                    };
                    fillCurrentWorld = mw;
                }
                if (minimapDragging)
                {
                    sf::Vector2f cavePos;
                    if (editorPanel.getMinimapCavePos(vp, PANEL_X, TOOLBAR_H, cavePos))
                        caveCamera.setCentre(cavePos);
                }
                if (vsbDragging)
                {
                    float delta    = vp.y - vsbDragStartY;
                    float camRange = camMaxY - camMinY;
                    float ny = std::round((vsbDragStartCamY + delta / (VSB_EFF_H - vThumbH) * camRange) / 32.f) * 32.f;
                    caveCamera.setCentre({caveCamera.getCenter().x, ny});
                }
                if (hsbDragging)
                {
                    float delta    = vp.x - hsbDragStartX;
                    float camRange = camMaxX - camMinX;
                    float nx = std::round((hsbDragStartCamX + delta / (HSB_EFF_W - hThumbW) * camRange) / 32.f) * 32.f;
                    caveCamera.setCentre({nx, caveCamera.getCenter().y});
                }
                editorPanel.handleDrag(vp, PANEL_X, TOOLBAR_H);
            }
        }

        {
            const float scale = static_cast<float>(window.getSize().y) / static_cast<float>(WIN_H);
            ImGui::GetIO().FontGlobalScale     = scale;
            ImGui::GetStyle().FramePadding     = ImVec2(4.f * scale, 3.5f * scale);
            ImGui::GetStyle().ItemSpacing      = ImVec2(8.f * scale, 4.f * scale);
            ImGui::GetStyle().Colors[ImGuiCol_MenuBarBg] = ImVec4(212/255.f, 208/255.f, 200/255.f, 1.f);
            ImGui::GetStyle().Colors[ImGuiCol_PopupBg]  = ImVec4(212/255.f, 208/255.f, 200/255.f, 1.f);
            ImGui::GetStyle().Colors[ImGuiCol_Text]         = ImVec4(0.f, 0.f, 0.f, 1.f);
            ImGui::GetStyle().Colors[ImGuiCol_TextDisabled] = ImVec4(0.f, 0.f, 0.f, 1.f);
            ImGui::GetStyle().Colors[ImGuiCol_Separator]= ImVec4(0.5f, 0.5f, 0.5f, 1.f);
            ImGui::GetStyle().Colors[ImGuiCol_Border]   = ImVec4(0.f, 0.f, 0.f, 1.f);
            ImGui::GetStyle().PopupBorderSize           = 1.f;
        }
        ImGui::SFML::Update(window, deltaClock.restart());

        if (arrowCooldown > 0) --arrowCooldown;
        {
            bool L = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left);
            bool R = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right);
            bool U = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up);
            bool D = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down);

            if ((L || R || U || D) && arrowCooldown == 0)
            {
                sf::Vector2f c = caveCamera.getCenter();
                if (L) c.x -= 32.f;
                if (R) c.x += 32.f;
                if (U) c.y -= 32.f;
                if (D) c.y += 32.f;
                caveCamera.setCentre(c);
                arrowCooldown = 8;
            }
        }

        toolbar.draw(&editorPanel, m_developerMode);
        drawEditorPopupClickBlocker(m_showCavesList);
        drawCavesListWindow(currentCaveIndex, loadedFile);

        // Right-click Simulate button ? speed dropdown (only while simulating).
        {
            if (m_openSimSpeedMenu)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##sim_speed");
                m_openSimSpeedMenu = false;
            }
            if (ImGui::BeginPopup("##sim_speed"))
            {
                ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(212 / 255.f, 208 / 255.f, 200 / 255.f, 1.f));
                if (ImGui::MenuItem("Pause", nullptr, m_simSpeed == 0))
                    setSimSpeed(0);
                if (ImGui::MenuItem("Normal speed", nullptr, m_simSpeed == 1))
                    setSimSpeed(1);
                if (ImGui::MenuItem("2x speed", nullptr, m_simSpeed == 2))
                    setSimSpeed(2);
                if (ImGui::MenuItem("10x speed", nullptr, m_simSpeed == 10))
                    setSimSpeed(10);
                ImGui::PopStyleColor();
                ImGui::EndPopup();
            }
        }

        // Right-click tile picker popup
        {
            if (openTilePicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##tools_ctx");
                openTilePicker = false;
            }
            toolbar.drawToolsContextPopup(&editorPanel);
        }

        {
            if (openCosmicPicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##cosmic_variant");
                openCosmicPicker = false;
            }
            if (ImGui::BeginPopup("##cosmic_variant"))
            {
                for (const auto& variant : Cave::Entity::Cosmic::VARIANTS)
                {
                    const bool selected = editorPanel.getSpaceSlotType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setSpaceSlotType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openPegulPicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##pegul_variant");
                openPegulPicker = false;
            }
            if (ImGui::BeginPopup("##pegul_variant"))
            {
                for (const auto& variant : Cave::Entity::Pegul::VARIANTS)
                {
                    const bool selected = editorPanel.getPegulType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setPegulType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openFusionPicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##fusion_variant");
                openFusionPicker = false;
            }
            if (ImGui::BeginPopup("##fusion_variant"))
            {
                for (const auto& variant : Cave::Entity::Fusion::VARIANTS)
                {
                    const bool selected = editorPanel.getFusionType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setFusionType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openHiveMatriarchPicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##hive_matriarch_variant");
                openHiveMatriarchPicker = false;
            }
            if (ImGui::BeginPopup("##hive_matriarch_variant"))
            {
                for (const auto& variant : Cave::Entity::HiveMatriarch::VARIANTS)
                {
                    const bool selected = editorPanel.getHiveMatriarchType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setHiveMatriarchType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openHiveWallPicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##hive_wall_variant");
                openHiveWallPicker = false;
            }
            if (ImGui::BeginPopup("##hive_wall_variant"))
            {
                for (const auto& variant : Cave::Entity::HiveWall::VARIANTS)
                {
                    const bool selected = editorPanel.getHiveWallType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setHiveWallType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openPyrozoPicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##pyrozo_variant");
                openPyrozoPicker = false;
            }
            if (ImGui::BeginPopup("##pyrozo_variant"))
            {
                for (const auto& variant : Cave::Entity::Pyrozo::VARIANTS)
                {
                    const bool selected = editorPanel.getPyrozoType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setPyrozoType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openAngelPicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##angel_variant");
                openAngelPicker = false;
            }
            if (ImGui::BeginPopup("##angel_variant"))
            {
                for (const auto& variant : Cave::Entity::Angel::VARIANTS)
                {
                    const bool selected = editorPanel.getAngelType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setAngelType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openSoulPicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##soul_variant");
                openSoulPicker = false;
            }
            if (ImGui::BeginPopup("##soul_variant"))
            {
                for (const auto& variant : Cave::Entity::Soul::VARIANTS)
                {
                    const bool selected = editorPanel.getSoulType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setSoulType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openJimlinPicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##jimlin_variant");
                openJimlinPicker = false;
            }
            if (ImGui::BeginPopup("##jimlin_variant"))
            {
                for (const auto& variant : Cave::Entity::Jimlin::VARIANTS)
                {
                    const bool selected = editorPanel.getJimlinType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setJimlinType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openGatePicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##gate_variant");
                openGatePicker = false;
            }
            if (ImGui::BeginPopup("##gate_variant"))
            {
                for (const auto& variant : Cave::Entity::Gate::VARIANTS)
                {
                    const bool selected = editorPanel.getGateType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setGateType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openMossPicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##moss_variant");
                openMossPicker = false;
            }
            if (ImGui::BeginPopup("##moss_variant"))
            {
                for (const auto& variant : Cave::Entity::Moss::VARIANTS)
                {
                    const bool selected = editorPanel.getMossType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setMossType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openSandPicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##sand_variant");
                openSandPicker = false;
            }
            if (ImGui::BeginPopup("##sand_variant"))
            {
                for (const auto& variant : Cave::Entity::Sand::VARIANTS)
                {
                    const bool selected = editorPanel.getSandType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setSandType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openJimlinBlockPicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##jimlin_block_variant");
                openJimlinBlockPicker = false;
            }
            if (ImGui::BeginPopup("##jimlin_block_variant"))
            {
                for (const auto& variant : Cave::Entity::JimlinBlock::VARIANTS)
                {
                    const bool selected = editorPanel.getJimlinBlockType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setJimlinBlockType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openJimlinShipPicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##jimlin_ship_variant");
                openJimlinShipPicker = false;
            }
            if (ImGui::BeginPopup("##jimlin_ship_variant"))
            {
                for (const auto& variant : Cave::Entity::JimlinShipInactive::VARIANTS)
                {
                    const bool selected = editorPanel.getJimlinShipType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setJimlinShipType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openWellProps)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##well_props");
                openWellProps = false;
            }
            if (ImGui::IsPopupOpen("##well_props"))
                ImGui::SetNextWindowSize(ImVec2(260.f, 0.f), ImGuiCond_Always);
            pushEditorDialogStyle();
            if (ImGui::BeginPopup("##well_props"))
            {
                if (wellPropsIndex < 0 || wellPropsIndex >= map.width * map.height
                    || map.caveEntities[wellPropsIndex].getType() != Cave::Entity::Type::Well)
                {
                    ImGui::CloseCurrentPopup();
                }
                else
                {
                    using W = Cave::Entity::Well;
                    int packed = map.caveEntities[wellPropsIndex].targetIndex;
                    Cave::Entity::Type monster = W::unpackMonster(packed);
                    float rate = W::unpackRate(packed);
                    int current = 0;
                    const int nOpts = static_cast<int>(sizeof(W::SUMMON_OPTIONS) / sizeof(W::SUMMON_OPTIONS[0]));
                    for (int i = 0; i < nOpts; ++i)
                        if (W::SUMMON_OPTIONS[i].type == monster) current = i;

                    ImGui::TextUnformatted("Well");
                    ImGui::Separator();
                    ImGui::TextUnformatted("Monster");
                    ImGui::SetNextItemWidth(-1.f);
                    if (ImGui::BeginCombo("##well_monster", W::SUMMON_OPTIONS[current].label))
                    {
                        for (int i = 0; i < nOpts; ++i)
                        {
                            bool selected = (i == current);
                            if (ImGui::Selectable(W::SUMMON_OPTIONS[i].label, selected))
                            {
                                current = i;
                                monster = W::SUMMON_OPTIONS[i].type;
                            }
                            if (selected) ImGui::SetItemDefaultFocus();
                        }
                        ImGui::EndCombo();
                    }
                    ImGui::Spacing();
                    ImGui::Dummy(ImVec2(0.f, ImGui::GetTextLineHeight() * 0.35f));
                    ImGui::BeginChild("##well_rate_box",
                        ImVec2(-1.f, ImGui::GetFrameHeightWithSpacing() + 16.f), true);
                    ImGui::Dummy(ImVec2(0.f, 4.f));
                    drawWin98SliderFloat("##well_rate", &rate, 0.f, 5.f);
                    ImGui::EndChild();
                    {
                        const ImVec2 rmin = ImGui::GetItemRectMin();
                        const char* rateTitle = " Rate ";
                        const ImVec2 ts = ImGui::CalcTextSize(rateTitle);
                        const ImVec2 tp(rmin.x + 8.f, rmin.y - ts.y * 0.5f);
                        ImDrawList* dl = ImGui::GetWindowDrawList();
                        dl->AddRectFilled(tp, ImVec2(tp.x + ts.x, tp.y + ts.y), ImGui::GetColorU32(kEditorBeige));
                        dl->AddText(tp, ImGui::GetColorU32(kEditorBlack), rateTitle);
                    }
                    ImGui::Spacing();
                    ImGui::TextUnformatted("Cap");
                    {
                        auto& wellEnt = map.caveEntities[wellPropsIndex];
                        static int editingWell = -1;
                        static char capBuf[8] = {};
                        if (editingWell != wellPropsIndex) {
                            editingWell = wellPropsIndex;
                            std::snprintf(capBuf, sizeof(capBuf), "%d", W::getCap(wellEnt));
                        }
                        ImGui::SetNextItemWidth(-1.f);
                        ImGui::InputText("##well_cap", capBuf, sizeof(capBuf),
                            ImGuiInputTextFlags_CharsDecimal
                            | ImGuiInputTextFlags_AutoSelectAll);
                        if (ImGui::IsItemDeactivatedAfterEdit()) {
                            int parsed = std::atoi(capBuf);
                            if (capBuf[0] == '\0' || parsed < W::CAP_MIN)
                                parsed = W::CAP_MIN;
                            if (parsed > W::CAP_MAX)
                                parsed = W::CAP_MAX;
                            parsed = W::clampCap(parsed);
                            if (parsed != W::getCap(wellEnt)) {
                                W::setCap(wellEnt, parsed);
                                m_isDirty = true;
                            }
                            std::snprintf(capBuf, sizeof(capBuf), "%d", parsed);
                        }
                    }
                    const int newPacked = W::pack(monster, rate);
                    if (newPacked != packed)
                    {
                        map.caveEntities[wellPropsIndex].targetIndex = newPacked;
                        m_isDirty = true;
                    }
                }
                ImGui::EndPopup();
            }
            popEditorDialogStyle();
        }

        {
            if (openPortalProps)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##portal_props");
                openPortalProps = false;
            }
            if (ImGui::IsPopupOpen("##portal_props"))
                ImGui::SetNextWindowSize(ImVec2(240.f, 0.f), ImGuiCond_Always);
            pushEditorDialogStyle();
            if (ImGui::BeginPopup("##portal_props"))
            {
                if (wellPropsIndex < 0 || wellPropsIndex >= map.width * map.height
                    || map.caveEntities[wellPropsIndex].getType() != Cave::Entity::Type::Portal)
                {
                    ImGui::CloseCurrentPopup();
                }
                else
                {
                    using P = Cave::Entity::Portal;
                    int packed = map.caveEntities[wellPropsIndex].targetIndex;
                    int id = P::unpackId(packed);
                    int link = P::unpackLink(packed);

                    std::vector<int> otherIds;
                    for (int i = 0; i < map.width * map.height; ++i) {
                        if (i == wellPropsIndex) continue;
                        if (map.caveEntities[i].getType() != Cave::Entity::Type::Portal) continue;
                        const int otherId = P::unpackId(map.caveEntities[i].targetIndex);
                        if (std::find(otherIds.begin(), otherIds.end(), otherId) == otherIds.end())
                            otherIds.push_back(otherId);
                    }
                    std::sort(otherIds.begin(), otherIds.end());

                    ImGui::TextUnformatted("Portal");
                    ImGui::Separator();
                    ImGui::TextUnformatted("Number");
                    ImGui::SetNextItemWidth(-1.f);
                    if (ImGui::InputInt("##portal_id", &id))
                        id = std::clamp(id, 0, P::ID_MAX);

                    char linkPreview[32];
                    std::snprintf(linkPreview, sizeof(linkPreview), "%d", link);
                    ImGui::TextUnformatted("Link to");
                    ImGui::SetNextItemWidth(-1.f);
                    if (ImGui::BeginCombo("##portal_link", linkPreview))
                    {
                        for (int otherId : otherIds)
                        {
                            char label[32];
                            std::snprintf(label, sizeof(label), "%d", otherId);
                            bool selected = (link == otherId);
                            if (ImGui::Selectable(label, selected))
                                link = otherId;
                            if (selected) ImGui::SetItemDefaultFocus();
                        }
                        ImGui::EndCombo();
                    }
                    ImGui::TextUnformatted("Link number");
                    ImGui::SetNextItemWidth(-1.f);
                    if (ImGui::InputInt("##portal_link_num", &link))
                        link = std::clamp(link, 0, P::ID_MAX);

                    const int newPacked = P::pack(id, link);
                    if (newPacked != packed)
                    {
                        map.caveEntities[wellPropsIndex].targetIndex = newPacked;
                        m_isDirty = true;
                    }
                }
                ImGui::EndPopup();
            }
            popEditorDialogStyle();
        }

        {
            if (openQuestoProps)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##questo_props");
                openQuestoProps = false;
            }
            if (ImGui::IsPopupOpen("##questo_props"))
                ImGui::SetNextWindowSize(ImVec2(260.f, 0.f), ImGuiCond_Always);
            pushEditorDialogStyle();
            if (ImGui::BeginPopup("##questo_props"))
            {
                if (wellPropsIndex < 0 || wellPropsIndex >= map.width * map.height
                    || map.caveEntities[wellPropsIndex].getType() != Cave::Entity::Type::Questo)
                {
                    ImGui::CloseCurrentPopup();
                }
                else
                {
                    using Q = Cave::Entity::Questo;
                    using W = Cave::Entity::Well;
                    auto& ent = map.caveEntities[wellPropsIndex];
                    int kind = Q::kind(ent);
                    if (kind < Q::KIND_KILL || kind > Q::KIND_PETS) kind = Q::KIND_KILL;
                    Cave::Entity::Type monster = Q::monster(ent);
                    int count = Q::count(ent);

                    const char* kindLabels[] = {
                        "Kill monsters",
                        "Deliver trapped monsters",
                        "Deliver pets"
                    };
                    ImGui::TextUnformatted("Questo");
                    ImGui::Separator();
                    ImGui::TextUnformatted("Quest");
                    ImGui::SetNextItemWidth(-1.f);
                    if (ImGui::BeginCombo("##questo_kind", kindLabels[kind - 1]))
                    {
                        for (int i = 0; i < 3; ++i)
                        {
                            const bool selected = (kind == i + 1);
                            if (ImGui::Selectable(kindLabels[i], selected))
                                kind = i + 1;
                            if (selected) ImGui::SetItemDefaultFocus();
                        }
                        ImGui::EndCombo();
                    }
                    if (kind != Q::KIND_PETS)
                    {
                        struct QuestMonster {
                            const char* label;
                            Cave::Entity::Type type;
                        };
                        std::vector<QuestMonster> opts;
                        const int nOpts = static_cast<int>(sizeof(W::SUMMON_OPTIONS) / sizeof(W::SUMMON_OPTIONS[0]));
                        opts.reserve(static_cast<size_t>(nOpts) + 1);
                        for (int i = 0; i < nOpts; ++i) {
                            if (kind == Q::KIND_CAPTURE
                                && W::SUMMON_OPTIONS[i].type == Cave::Entity::Type::Angel)
                                continue;
                            opts.push_back({ W::SUMMON_OPTIONS[i].label, W::SUMMON_OPTIONS[i].type });
                            if (kind == Q::KIND_KILL
                                && W::SUMMON_OPTIONS[i].type == Cave::Entity::Type::Angel)
                                opts.push_back({ "Chaos", Cave::Entity::Type::Chaos });
                        }
                        int current = 0;
                        bool found = false;
                        for (int i = 0; i < static_cast<int>(opts.size()); ++i) {
                            if (opts[static_cast<size_t>(i)].type == monster) {
                                current = i;
                                found = true;
                                break;
                            }
                        }
                        if (!found && !opts.empty()) {
                            current = 0;
                            monster = opts[0].type;
                        }
                        ImGui::TextUnformatted("Monster");
                        ImGui::SetNextItemWidth(-1.f);
                        const char* currentLabel = opts.empty() ? "" : opts[static_cast<size_t>(current)].label;
                        if (ImGui::BeginCombo("##questo_monster", currentLabel))
                        {
                            for (int i = 0; i < static_cast<int>(opts.size()); ++i)
                            {
                                const bool selected = (i == current);
                                if (ImGui::Selectable(opts[static_cast<size_t>(i)].label, selected))
                                {
                                    current = i;
                                    monster = opts[static_cast<size_t>(i)].type;
                                }
                                if (selected) ImGui::SetItemDefaultFocus();
                            }
                            ImGui::EndCombo();
                        }
                    }
                    ImGui::TextUnformatted("Number");
                    ImGui::SetNextItemWidth(-1.f);
                    if (ImGui::InputInt("##questo_count", &count))
                        count = std::clamp(count, 1, Q::COUNT_MAX);
                    const int monsterId = (kind == Q::KIND_PETS)
                        ? static_cast<int>(Cave::Entity::Type::Pet)
                        : static_cast<int>(monster);
                    const int packed = Q::pack(kind, monsterId, count);
                    if (packed != ent.homeIndex)
                    {
                        Q::setQuest(ent, kind, monsterId, count);
                        m_isDirty = true;
                    }
                }
                ImGui::EndPopup();
            }
            popEditorDialogStyle();
        }

        {
            if (openSingerPicker)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##singer_variant");
                openSingerPicker = false;
            }
            if (ImGui::BeginPopup("##singer_variant"))
            {
                for (const auto& variant : Cave::Entity::SingerDoor::VARIANTS)
                {
                    const bool selected = editorPanel.getSingerType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected))
                        editorPanel.setSingerType(variant.type);
                }
                ImGui::EndPopup();
            }
        }

        {
            if (openSingerBlockProps)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##singer_block_props");
                openSingerBlockProps = false;
            }
            if (ImGui::IsPopupOpen("##singer_block_props"))
                ImGui::SetNextWindowSize(ImVec2(220.f, 0.f), ImGuiCond_Always);
            pushEditorDialogStyle();
            if (ImGui::BeginPopup("##singer_block_props"))
            {
                if (wellPropsIndex < 0 || wellPropsIndex >= map.width * map.height
                    || map.caveEntities[wellPropsIndex].getType() != Cave::Entity::Type::SingerBlock)
                {
                    ImGui::CloseCurrentPopup();
                }
                else
                {
                    using B = Cave::Entity::SingerBlock;
                    auto& ent = map.caveEntities[wellPropsIndex];
                    int note = B::note(ent);
                    ImGui::TextUnformatted("Singer Block");
                    ImGui::Separator();
                    ImGui::TextUnformatted("Note");
                    ImGui::SetNextItemWidth(-1.f);
                    if (ImGui::BeginCombo("##singer_note", B::label(note)))
                    {
                        for (int i = 0; i < B::NOTE_COUNT; ++i)
                        {
                            const bool selected = (note == i);
                            if (ImGui::Selectable(B::label(i), selected))
                                note = i;
                            if (selected) ImGui::SetItemDefaultFocus();
                        }
                        ImGui::EndCombo();
                    }
                    if (note != B::note(ent))
                    {
                        B::setNote(ent, note);
                        m_isDirty = true;
                    }
                    int band = Cave::Entity::singerBand(ent);
                    ImGui::TextUnformatted("Band");
                    ImGui::SetNextItemWidth(-1.f);
                    if (ImGui::InputInt("##singer_block_band", &band))
                        band = std::clamp(band, 0, Cave::Entity::SINGER_BAND_MAX);
                    if (band != Cave::Entity::singerBand(ent))
                    {
                        Cave::Entity::setSingerBand(ent, band);
                        m_isDirty = true;
                    }
                }
                ImGui::EndPopup();
            }
            popEditorDialogStyle();
        }

        {
            if (openSingerBandProps)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##singer_band_props");
                openSingerBandProps = false;
            }
            if (ImGui::IsPopupOpen("##singer_band_props"))
                ImGui::SetNextWindowSize(ImVec2(220.f, 0.f), ImGuiCond_Always);
            pushEditorDialogStyle();
            if (ImGui::BeginPopup("##singer_band_props"))
            {
                const bool ok = wellPropsIndex >= 0 && wellPropsIndex < map.width * map.height
                    && (map.caveEntities[wellPropsIndex].getType() == Cave::Entity::Type::Singer
                        || map.caveEntities[wellPropsIndex].getType() == Cave::Entity::Type::SingerDoor);
                if (!ok)
                {
                    ImGui::CloseCurrentPopup();
                }
                else
                {
                    auto& ent = map.caveEntities[wellPropsIndex];
                    ImGui::TextUnformatted(ent.getType() == Cave::Entity::Type::Singer
                        ? "Singer" : "Singer Door");
                    ImGui::Separator();
                    int band = Cave::Entity::singerBand(ent);
                    ImGui::TextUnformatted("Band");
                    ImGui::SetNextItemWidth(-1.f);
                    if (ImGui::InputInt("##singer_band", &band))
                        band = std::clamp(band, 0, Cave::Entity::SINGER_BAND_MAX);
                    if (band != Cave::Entity::singerBand(ent))
                    {
                        Cave::Entity::setSingerBand(ent, band);
                        m_isDirty = true;
                    }
                    if (ent.getType() == Cave::Entity::Type::Singer)
                    {
                        int difficulty = Cave::Entity::singerEasy(ent) ? 0 : 1;
                        ImGui::TextUnformatted("Difficulty");
                        ImGui::SetNextItemWidth(-1.f);
                        const char* difficultyLabel = difficulty == 0 ? "Easy" : "Hard";
                        if (ImGui::BeginCombo("##singer_difficulty", difficultyLabel))
                        {
                            if (ImGui::Selectable("Easy", difficulty == 0))
                                difficulty = 0;
                            if (ImGui::Selectable("Hard", difficulty == 1))
                                difficulty = 1;
                            ImGui::EndCombo();
                        }
                        const bool easy = difficulty == 0;
                        if (easy != Cave::Entity::singerEasy(ent))
                        {
                            Cave::Entity::setSingerEasy(ent, easy);
                            m_isDirty = true;
                        }
                    }
                }
                ImGui::EndPopup();
            }
            popEditorDialogStyle();
        }

        {
            static bool genomBehavioursPage = false;
            if (openGenomProps)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##genom_props");
                genomBehavioursPage = false;
                openGenomProps = false;
            }
            if (ImGui::IsPopupOpen("##genom_props"))
                ImGui::SetNextWindowSize(ImVec2(280.f, 0.f), ImGuiCond_Always);
            pushEditorDialogStyle();
            if (ImGui::BeginPopup("##genom_props"))
            {
                using G = Cave::Entity::Genom;

                bool randomize = editorPanel.getGenomRandomize();
                ImGui::TextUnformatted(genomBehavioursPage ? "Genom Behaviours" : "Genom");
                ImGui::Separator();
                if (ImGui::Checkbox("Randomize", &randomize))
                    editorPanel.setGenomRandomize(randomize);
                randomize = editorPanel.getGenomRandomize();

                int look = editorPanel.getGenomPaletteLook();
                int hue = G::hue(look);
                float sat = G::saturation(look);
                int wings = G::wings(look);
                int legs = G::legs(look);
                int spikes = G::spikes(look);
                int body = G::body(look);
                int eyes = G::eyes(look);
                int mouth = G::mouth(look);
                // Palette entity holds the live sample while Randomize is on.
                int move = editorPanel.getGenomPaletteMovement();
                bool canBreed = editorPanel.getGenomPaletteCanBreed();
                bool dropDiamonds = editorPanel.getGenomPaletteDropsDiamonds();

                ImGui::Spacing();
                {
                    ImGui::BeginGroup();
                    ImGui::TextUnformatted("Preview");
                    {
                        const sf::Texture& tiles = game.imageManager.getTexture(Image::Texture::CaveTiles);
                        const int frame = static_cast<int>(ImGui::GetTime() * 8.0) % G::FRAME_COUNT;
                        drawGenomLayerPreview(tiles, shaderManager.defaultShader(), look, frame, 2.f);
                    }
                    ImGui::EndGroup();
                    ImGui::SameLine();
                    ImGui::BeginGroup();
                    ImGui::Dummy(ImVec2(0.f, 18.f));
                    if (ImGui::Button(genomBehavioursPage ? "Visuals" : "Behaviours",
                            ImVec2(110.f, 0.f)))
                        genomBehavioursPage = !genomBehavioursPage;
                    ImGui::EndGroup();
                }
                ImGui::Spacing();

                if (randomize)
                    ImGui::BeginDisabled();

                if (genomBehavioursPage) {
                    if (ImGui::Checkbox("breeding", &canBreed))
                        editorPanel.setGenomCanBreed(canBreed);
                    if (ImGui::Checkbox("drop diamonds on death", &dropDiamonds))
                        editorPanel.setGenomDropsDiamonds(dropDiamonds);

                    ImGui::Spacing();
                    ImGui::TextUnformatted("Movement");
                    ImGui::Separator();
                    for (int i = 0; i < G::MOVE_COUNT; ++i) {
                        bool checked = (move == i);
                        if (ImGui::Checkbox(G::movementName(i), &checked) && checked) {
                            editorPanel.setGenomMovement(i);
                            move = i;
                        }
                    }
                }
                else {
                    bool changed = false;
                    changed |= drawGenomPartCombo("Body", "##genom_body", &body, G::BODY_VARIANTS, false);
                    changed |= drawGenomPartCombo("Eyes", "##genom_eyes", &eyes, G::EYES_VARIANTS, false);
                    changed |= drawGenomPartCombo("Mouth", "##genom_mouth", &mouth, G::MOUTH_VARIANTS, true);
                    changed |= drawGenomPartCombo("Wings", "##genom_wings", &wings, G::WINGS_VARIANTS, true);
                    changed |= drawGenomPartCombo("Legs", "##genom_legs", &legs, G::LEGS_VARIANTS, true);
                    changed |= drawGenomPartCombo("Spikes", "##genom_spikes", &spikes, G::SPIKES_VARIANTS, true);

                    ImGui::Spacing();
                    ImGui::TextUnformatted("Hue");
                    ImGui::BeginChild("##genom_hue_box",
                        ImVec2(-1.f, ImGui::GetFrameHeightWithSpacing() + 16.f), true);
                    ImGui::Dummy(ImVec2(0.f, 4.f));
                    {
                        float hueF = static_cast<float>(hue);
                        if (drawWin98SliderFloat("##genom_hue", &hueF, 0.f, 255.f)) {
                            hue = static_cast<int>(hueF + 0.5f);
                            changed = true;
                        }
                    }
                    ImGui::EndChild();

                    ImGui::Spacing();
                    ImGui::TextUnformatted("Saturation");
                    ImGui::BeginChild("##genom_sat_box",
                        ImVec2(-1.f, ImGui::GetFrameHeightWithSpacing() + 16.f), true);
                    ImGui::Dummy(ImVec2(0.f, 4.f));
                    if (drawWin98SliderFloat("##genom_sat", &sat, 0.125f, 1.f))
                        changed = true;
                    ImGui::EndChild();

                    if (changed) {
                        editorPanel.setGenomLook(G::enforceLook(
                            hue, G::satByteFromSaturation(sat), wings, legs, spikes, body, eyes, mouth));
                    }
                }

                if (randomize)
                    ImGui::EndDisabled();

                ImGui::EndPopup();
            }
            popEditorDialogStyle();
        }

        {
            if (openFishProps)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##fish_props");
                openFishProps = false;
            }
            if (ImGui::IsPopupOpen("##fish_props"))
                ImGui::SetNextWindowSize(ImVec2(280.f, 0.f), ImGuiCond_Always);
            pushEditorDialogStyle();
            if (ImGui::BeginPopup("##fish_props"))
            {
                using F = Cave::Entity::Fish;
                bool randomize = editorPanel.getFishRandomize();
                ImGui::TextUnformatted("Fish");
                ImGui::Separator();
                if (ImGui::Checkbox("Randomize", &randomize))
                    editorPanel.setFishRandomize(randomize);
                randomize = editorPanel.getFishRandomize();

                int look = editorPanel.getFishPaletteLook();
                int hue = F::hue(look);
                float sat = F::saturation(look);

                ImGui::Spacing();
                ImGui::TextUnformatted("Preview");
                {
                    const sf::Texture& tiles = game.imageManager.getTexture(Image::Texture::CaveTiles);
                    const int frame = static_cast<int>(ImGui::GetTime() * 8.0) % F::MOVE_COUNT;
                    const int tex = F::MOVE_RIGHT_BASE + frame;
                    constexpr unsigned tile = 32u;
                    const unsigned cols = tiles.getSize().x / tile;
                    static std::optional<sf::RenderTexture> fishPreviewRT;
                    if (!fishPreviewRT.has_value()) {
                        fishPreviewRT.emplace(sf::Vector2u(tile, tile));
                        fishPreviewRT->setSmooth(false);
                    }
                    fishPreviewRT->clear(sf::Color::Transparent);
                    sf::RenderStates states;
                    if (shaderManager.defaultShader())
                        states.shader = shaderManager.defaultShader();
                    if (cols > 0) {
                        const int tx = tex % static_cast<int>(cols);
                        const int ty = tex / static_cast<int>(cols);
                        sf::Sprite spr(tiles, sf::IntRect(
                            { tx * static_cast<int>(tile), ty * static_cast<int>(tile) },
                            { static_cast<int>(tile), static_cast<int>(tile) }));
                        spr.setColor(F::spriteTint(look));
                        fishPreviewRT->draw(spr, states);
                    }
                    fishPreviewRT->display();
                    ImGui::Image(*fishPreviewRT, sf::Vector2f(64.f, 64.f));
                }
                ImGui::Spacing();

                if (randomize)
                    ImGui::BeginDisabled();

                bool changed = false;
                ImGui::TextUnformatted("Hue");
                ImGui::BeginChild("##fish_hue_box",
                    ImVec2(-1.f, ImGui::GetFrameHeightWithSpacing() + 16.f), true);
                ImGui::Dummy(ImVec2(0.f, 4.f));
                {
                    float hueF = static_cast<float>(hue);
                    if (drawWin98SliderFloat("##fish_hue", &hueF, 0.f, 255.f)) {
                        hue = static_cast<int>(hueF + 0.5f);
                        changed = true;
                    }
                }
                ImGui::EndChild();

                ImGui::Spacing();
                ImGui::TextUnformatted("Saturation");
                ImGui::BeginChild("##fish_sat_box",
                    ImVec2(-1.f, ImGui::GetFrameHeightWithSpacing() + 16.f), true);
                ImGui::Dummy(ImVec2(0.f, 4.f));
                if (drawWin98SliderFloat("##fish_sat", &sat, 0.125f, 1.f))
                    changed = true;
                ImGui::EndChild();

                if (randomize)
                    ImGui::EndDisabled();

                if (changed) {
                    editorPanel.setFishLook(F::enforceLook(
                        hue, F::satByteFromSaturation(sat)));
                }

                ImGui::EndPopup();
            }
            popEditorDialogStyle();
        }

        {
            if (openPetProps)
            {
                ImGui::SetNextWindowPos(tilePickerPos, ImGuiCond_Always, ImVec2(0.f, 0.f));
                ImGui::OpenPopup("##pet_props");
                openPetProps = false;
            }
            if (ImGui::IsPopupOpen("##pet_props"))
                ImGui::SetNextWindowSize(ImVec2(280.f, 0.f), ImGuiCond_Always);
            pushEditorDialogStyle();
            if (ImGui::BeginPopup("##pet_props"))
            {
                using P = Cave::Entity::Pet;
                // Same Jimlin-slot variants as ##jimlin_variant so Pet can switch back.
                for (const auto& variant : Cave::Entity::Jimlin::VARIANTS)
                {
                    const bool selected = editorPanel.getJimlinType() == variant.type;
                    if (ImGui::MenuItem(variant.label, nullptr, selected)) {
                        editorPanel.setJimlinType(variant.type);
                        if (variant.type != Cave::Entity::Type::Pet)
                            ImGui::CloseCurrentPopup();
                    }
                }

                // Color UI only while Pet is still the active slot type.
                if (editorPanel.getJimlinType() == Cave::Entity::Type::Pet) {
                    ImGui::Separator();
                    bool randomize = editorPanel.getPetRandomize();
                    if (ImGui::Checkbox("Randomize", &randomize))
                        editorPanel.setPetRandomize(randomize);
                    randomize = editorPanel.getPetRandomize();

                    int look = editorPanel.getPetPaletteLook();
                    int hue = P::hue(look);
                    float sat = P::saturation(look);

                    ImGui::Spacing();
                    ImGui::TextUnformatted("Preview");
                    {
                        const sf::Texture& tiles = game.imageManager.getTexture(Image::Texture::CaveTiles);
                        const int frame = static_cast<int>(ImGui::GetTime() * 8.0) % P::FRAME_COUNT;
                        const int tex = P::FRAME_BASE + frame;
                        constexpr unsigned tile = 32u;
                        const unsigned cols = tiles.getSize().x / tile;
                        static std::optional<sf::RenderTexture> petPreviewRT;
                        if (!petPreviewRT.has_value()) {
                            petPreviewRT.emplace(sf::Vector2u(tile, tile));
                            petPreviewRT->setSmooth(false);
                        }
                        petPreviewRT->clear(sf::Color::Transparent);
                        sf::RenderStates states;
                        if (shaderManager.defaultShader())
                            states.shader = shaderManager.defaultShader();
                        if (cols > 0) {
                            const int tx = tex % static_cast<int>(cols);
                            const int ty = tex / static_cast<int>(cols);
                            sf::Sprite spr(tiles, sf::IntRect(
                                { tx * static_cast<int>(tile), ty * static_cast<int>(tile) },
                                { static_cast<int>(tile), static_cast<int>(tile) }));
                            spr.setColor(P::spriteTint(look));
                            petPreviewRT->draw(spr, states);
                        }
                        petPreviewRT->display();
                        ImGui::Image(*petPreviewRT, sf::Vector2f(64.f, 64.f));
                    }
                    ImGui::Spacing();

                    if (randomize)
                        ImGui::BeginDisabled();

                    bool changed = false;
                    ImGui::TextUnformatted("Hue");
                    ImGui::BeginChild("##pet_hue_box",
                        ImVec2(-1.f, ImGui::GetFrameHeightWithSpacing() + 16.f), true);
                    ImGui::Dummy(ImVec2(0.f, 4.f));
                    {
                        float hueF = static_cast<float>(hue);
                        if (drawWin98SliderFloat("##pet_hue", &hueF, 0.f, 255.f)) {
                            hue = static_cast<int>(hueF + 0.5f);
                            changed = true;
                        }
                    }
                    ImGui::EndChild();

                    ImGui::Spacing();
                    ImGui::TextUnformatted("Saturation");
                    ImGui::BeginChild("##pet_sat_box",
                        ImVec2(-1.f, ImGui::GetFrameHeightWithSpacing() + 16.f), true);
                    ImGui::Dummy(ImVec2(0.f, 4.f));
                    if (drawWin98SliderFloat("##pet_sat", &sat, 0.125f, 1.f))
                        changed = true;
                    ImGui::EndChild();

                    if (randomize)
                        ImGui::EndDisabled();

                    if (changed) {
                        editorPanel.setPetLook(P::enforceLook(
                            hue, P::satByteFromSaturation(sat)));
                    }
                }

                ImGui::EndPopup();
            }
            popEditorDialogStyle();
        }

        if (ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup))
            ImGui::GetIO().WantCaptureMouse = true;

        // Palette slot hover tip ? 0.5s dwell, then follow the cursor until you leave.
        if (!ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup))
        {
            sf::Vector2f tipVp = windowToVirtual(sf::Mouse::getPosition(window));
            int tipX = 0, tipY = 0;
            const bool overSlot = editorPanel.getPaletteSlotAt(tipVp, PANEL_X, TOOLBAR_H, tipX, tipY);
            if (!overSlot)
            {
                paletteTipSlotX = -1;
                paletteTipSlotY = -1;
            }
            else if (tipX != paletteTipSlotX || tipY != paletteTipSlotY)
            {
                paletteTipSlotX = tipX;
                paletteTipSlotY = tipY;
                paletteTipHoverClock.restart();
            }
            else if (paletteTipHoverClock.getElapsedTime().asSeconds() >= 0.5f)
            {
                const std::string tipName = editorPanel.getPaletteSlotName(tipX, tipY);
                if (!tipName.empty())
                {
                    const ImVec2 mouse = ImGui::GetMousePos();
                    // Far-right column: anchor tip to the left so it stays on-screen.
                    if (tipX >= 2)
                        ImGui::SetNextWindowPos(ImVec2(mouse.x - 14.f, mouse.y + 18.f),
                            ImGuiCond_Always, ImVec2(1.f, 0.f));
                    else
                        ImGui::SetNextWindowPos(ImVec2(mouse.x + 14.f, mouse.y + 18.f),
                            ImGuiCond_Always);
                    ImGui::SetNextWindowBgAlpha(0.94f);
                    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(1.f, 1.f, 0.85f, 1.f));
                    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.f, 0.f, 0.f, 1.f));
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.f, 0.f, 0.f, 1.f));
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.f, 3.f));
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.f);
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.f);
                    if (ImGui::Begin("##palette_slot_tip", nullptr,
                            ImGuiWindowFlags_NoDecoration
                            | ImGuiWindowFlags_NoInputs
                            | ImGuiWindowFlags_AlwaysAutoResize
                            | ImGuiWindowFlags_NoFocusOnAppearing
                            | ImGuiWindowFlags_NoNav
                            | ImGuiWindowFlags_NoSavedSettings
                            | ImGuiWindowFlags_NoMove))
                    {
                        ImGui::TextUnformatted(tipName.c_str());
                    }
                    ImGui::End();
                    ImGui::PopStyleVar(3);
                    ImGui::PopStyleColor(3);
                }
            }
        }
        else
        {
            paletteTipSlotX = -1;
            paletteTipSlotY = -1;
        }

        {
            sf::Vector2f vpf  = windowToVirtual(sf::Mouse::getPosition(window));
            sf::Vector2i rtPx = sf::Vector2i((int)vpf.x, (int)vpf.y);

            bool overToolbar = rtPx.y < (int)TOOLBAR_H;
            bool overVsb     = rtPx.x >= (int)VSB_X;
            bool overHsb     = rtPx.y >= (int)HSB_Y;

            if (!imguiBlocksEditorMouse() && !m_suppressEditorMouseUntilRelease
                && !overToolbar && !overVsb && !overHsb
                && !vsbDragging && !hsbDragging)
            {
                sf::View caveView = caveCamera.view();
                caveView.setViewport(sf::FloatRect(sf::Vector2f(CAVE_VP_X, CAVE_VP_Y),
                                                   sf::Vector2f(CAVE_VP_W, CAVE_VP_H)));
                sf::Vector2f mw = rt.mapPixelToCoords(rtPx, caveView);

                const int hoverX = std::clamp((int)mw.x / 32, 0, map.width  - 1);
                const int hoverY = std::clamp((int)mw.y / 32, 0, map.height - 1);
                editorPanel.setMouseTile(hoverX, hoverY);

                const bool shiftHeld = window.hasFocus()
                    && (sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::LShift)
                        || sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::RShift));
                const bool overCave = rtPx.x < (int)VSB_X && rtPx.y >= (int)TOOLBAR_H
                    && rtPx.y < (int)HSB_Y;

                if (shiftHeld && overCave)
                {
                    const int target = hoverY * map.width + hoverX;
                    const int prev = map.editorProbeIndex();
                    if (target != prev)
                    {
                        // Snapshot only sticks if this move shoves a pushable.
                        const bool snap = !m_simulating && !probeUndoSaved && prev >= 0;
                        if (snap)
                            saveUndoSnapshot(map);
                        const bool pushed = map.moveEditorProbeTo(target);
                        if (pushed && snap)
                            probeUndoSaved = true;
                        else if (snap && !m_undoStack.empty())
                            m_undoStack.pop_back();
                    }
                    else if (prev < 0)
                        map.setEditorProbe(target);
                }
                else
                {
                    map.clearEditorProbe();
                    probeUndoSaved = false;
                }

                if (window.hasFocus() && !shiftHeld
                    && sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) &&
                    editorPanel.getFillSelected() == 0)
                {
                    int tileX = (int)mw.x / 32;
                    int tileY = (int)mw.y / 32;
                    if (tileX >= paintMin() && tileX <= paintMaxX(map.width) &&
                        tileY >= paintMin() && tileY <= paintMaxY(map.height) &&
                        (tileX != lastPlacedX || tileY != lastPlacedY))
                    {
                        if (lastPlacedX == -1) saveUndoSnapshot(map);
                        Cave::Entity::Type type = editorPanel.getSelectedType();

                        bool canPlace = true;
                        if (type == Cave::Entity::Type::StartDoor ||
                            type == Cave::Entity::Type::ExitDoor)
                            canPlace = canPlaceStartOrExitDoor(map, type, tileY * map.width + tileX);
                        if (type == Cave::Entity::Type::Charger
                            && !map.canPlaceCharger(tileY * map.width + tileX))
                            canPlace = false;
                        if (Cave::Entity::isCosmic(type)
                            && !map.canPlaceCosmic(tileY * map.width + tileX, type))
                            canPlace = false;

                        if (canPlace)
                        {
                            Cave::Entity::Base e = editorPanel.getSelectedEntity();
                            map.placeEntity(tileY * map.width + tileX, e);
                            lastPlacedX = tileX;
                            lastPlacedY = tileY;
                        }
                    }
                }
                else { lastPlacedX = -1; lastPlacedY = -1; }
            }
            else
            {
                map.clearEditorProbe();
                probeUndoSaved = false;
            }
        }

        if (m_doSimulate)
        {
            m_doSimulate = false;
            if (m_simulating) stopSimulate(map, loadedFile, currentCaveIndex);
            else              startSimulate(map);
        }

        if (m_simulating)
        {
            // Speed is map updates (and ticks) per rendered frame; 0 = paused in sim mode.
            if (m_simSpeed <= 0)
                map.updateVisibleTiles(caveCamera);
            else
            {
                for (int step = 0; step < m_simSpeed; ++step)
                {
                    map.update(caveCamera);
                    Utils::incrementGlobalCounter();
                }
                map.updateVisibleTiles(caveCamera);
            }
        }
        else if (settings.animation)
        {
            map.update(caveCamera);
            map.updateVisibleTiles(caveCamera);
            Utils::incrementGlobalCounter();
        }
        else
        {
            map.updateVisibleTiles(caveCamera);
            Utils::incrementGlobalCounter();
        }
        game.soundManager.update();
        editorPanel.update(panelCamera, &caveCamera, &map, settings.animation, settings.fillMode);

        shaderManager.update();

        sf::View caveRenderView = caveCamera.view();
        caveRenderView.setViewport(sf::FloatRect(sf::Vector2f(CAVE_VP_X, CAVE_VP_Y),
                                                  sf::Vector2f(CAVE_VP_W, CAVE_VP_H)));
        rt.setView(rt.getDefaultView());
        rt.clear(sf::Color(20, 20, 20));
        blitCavePreview(rt);
        rt.setView(caveRenderView);
        map.drawQuestoBubbles(rt);

        if (map.editorProbeIndex() >= 0)
        {
            const int pi = map.editorProbeIndex();
            sf::RectangleShape probeBox({ 32.f, 32.f });
            probeBox.setPosition({ (float)((pi % map.width) * 32), (float)((pi / map.width) * 32) });
            probeBox.setFillColor(sf::Color(255, 220, 0, 70));
            probeBox.setOutlineColor(sf::Color::Yellow);
            probeBox.setOutlineThickness(2.f);
            rt.draw(probeBox);
        }

        if (fillDragging)
        {
            int fillMode = editorPanel.getFillSelected();
            if (settings.fillMode == Cave::FillMode::Line && (fillMode == 1 || fillMode == 2))
            {
                sf::Vector2f a = fillStartWorld;
                sf::Vector2f b = fillCurrentWorld;
                float len = std::hypot(b.x - a.x, b.y - a.y);
                float angle = std::atan2(b.y - a.y, b.x - a.x) * 180.f / 3.14159265f;
                sf::RectangleShape lineShape({len, 2.f});
                lineShape.setPosition(a);
                lineShape.setRotation(sf::degrees(angle));
                lineShape.setFillColor(sf::Color::Yellow);
                rt.draw(lineShape);
            }
            else if (settings.fillMode == Cave::FillMode::Ellipse && (fillMode == 1 || fillMode == 2))
            {
                float wx0 = std::min(fillStartWorld.x, fillCurrentWorld.x);
                float wy0 = std::min(fillStartWorld.y, fillCurrentWorld.y);
                float wx1 = std::max(fillStartWorld.x, fillCurrentWorld.x);
                float wy1 = std::max(fillStartWorld.y, fillCurrentWorld.y);
                float rx = (wx1 - wx0) * 0.5f;
                float ry = (wy1 - wy0) * 0.5f;
                if (rx > 0.f && ry > 0.f)
                {
                    constexpr int N = 64;
                    float cx = (wx0 + wx1) * 0.5f;
                    float cy = (wy0 + wy1) * 0.5f;
                    for (int i = 0; i < N; ++i)
                    {
                        float t0 = i       * 2.f * 3.14159265f / N;
                        float t1 = (i + 1) * 2.f * 3.14159265f / N;
                        sf::Vector2f a(cx + rx * std::cos(t0), cy + ry * std::sin(t0));
                        sf::Vector2f b(cx + rx * std::cos(t1), cy + ry * std::sin(t1));
                        float len   = std::hypot(b.x - a.x, b.y - a.y);
                        float angle = std::atan2(b.y - a.y, b.x - a.x) * 180.f / 3.14159265f;
                        sf::RectangleShape seg({len, 2.f});
                        seg.setPosition(a);
                        seg.setRotation(sf::degrees(angle));
                        seg.setFillColor(sf::Color::Yellow);
                        rt.draw(seg);
                    }
                }
            }
            else
            {
                float wx0 = std::min(fillStartWorld.x, fillCurrentWorld.x);
                float wy0 = std::min(fillStartWorld.y, fillCurrentWorld.y);
                float wx1 = std::max(fillStartWorld.x, fillCurrentWorld.x);
                float wy1 = std::max(fillStartWorld.y, fillCurrentWorld.y);
                fillPreview.setPosition(sf::Vector2f(wx0, wy0));
                fillPreview.setSize(sf::Vector2f(wx1 - wx0, wy1 - wy0));
                fillPreview.setFillColor(sf::Color::Transparent);
                rt.draw(fillPreview);
            }
        }

        if (selectDragging || (m_hasSelection && editorPanel.isSelectTool()))
        {
            int x0, y0, x1, y1;
            if (selectDragging)
            {
                x0 = std::min(fillStartTile.x, fillCurrentTile.x);
                y0 = std::min(fillStartTile.y, fillCurrentTile.y);
                x1 = std::max(fillStartTile.x, fillCurrentTile.x);
                y1 = std::max(fillStartTile.y, fillCurrentTile.y);
            }
            else
            {
                x0 = m_selX0; y0 = m_selY0; x1 = m_selX1; y1 = m_selY1;
            }
            fillPreview.setPosition(sf::Vector2f((float)x0 * 32.f, (float)y0 * 32.f));
            fillPreview.setSize(sf::Vector2f((float)(x1 - x0 + 1) * 32.f, (float)(y1 - y0 + 1) * 32.f));
            fillPreview.setFillColor(sf::Color::Transparent);
            fillPreview.setOutlineColor(sf::Color::Yellow);
            rt.draw(fillPreview);
            fillPreview.setFillColor(sf::Color::Transparent);
            fillPreview.setOutlineColor(sf::Color::Yellow);
        }

        sf::View panelRenderView = panelCamera.view();
        panelRenderView.setViewport(sf::FloatRect(sf::Vector2f(PANEL_VP_X, PANEL_VP_Y),
                                                   sf::Vector2f(PANEL_VP_W, PANEL_VP_H)));
        rt.setView(panelRenderView);
        rt.draw(editorPanel, shaderManager.currentShader());

        rt.setView(rt.getDefaultView());
        for (float y = VSB_EFF_Y; y < VSB_EFF_Y + VSB_EFF_H; y += SB_THICK)
        {
            sbBgTile.setPosition({VSB_X, y});
            rt.draw(sbBgTile);
        }
        for (float x = HSB_EFF_X; x < HSB_EFF_X + HSB_EFF_W; x += SB_THICK)
        {
            sbBgTile.setPosition({x, HSB_Y});
            rt.draw(sbBgTile);
        }
        rt.draw(sbCorner);
        rt.draw(vsbArrUp);   rt.draw(vsbArrDown);
        rt.draw(hsbArrLeft); rt.draw(hsbArrRight);
        rt.draw(vsbThumb);   rt.draw(hsbThumb);

        rt.display();

        auto loadCaveAt = [&](int newIndex)
        {
            if (m_simulating) stopSimulate(map, loadedFile, currentCaveIndex, false);
            if (newIndex < 0 || newIndex >= (int)loadedFile.caves.size()) return;
            if (newIndex != currentCaveIndex)
                syncCurrentCave(map, loadedFile, currentCaveIndex);
            currentCaveIndex = newIndex;
            const Cave::Data& caveData = loadedFile.caves[currentCaveIndex];
            game.setCaveProperties(caveData.properties);
            originalProps = caveData.properties;
            auto p = game.getCaveProperties();
            map.generateMap(&p, caveData.tileData, caveData.wells, caveData.portals, caveData.cosmics, caveData.genoms, caveData.hiveBubbles, caveData.waterUnders, caveData.trapFulls, caveData.elixirSurfaceUnders, caveData.quests, caveData.singerBands);
            map.setEditorMode();
            syncCaveBounds();
            caveCamera.setCentre(sf::Vector2f(caveCamera.getSize().x / 2.f, caveCamera.getSize().y / 2.f));
            lastPlacedX = -1; lastPlacedY = -1;
            m_hasSelection = false;
            updateTitle();
        };

        // Exit handles Simulate stop itself (yes/no/cancel) so Cancel can abort quitting.
        if (m_simulating && (m_doNewFile || m_doOpenFile || m_doSaveFile || m_doSaveFileAs
            || m_doNextLevel || m_doPrevLevel || m_doInsertLevel || m_doDeleteLevel
            || m_doClearLevel || m_doCopyLevel || m_doPasteLevel || m_doCopySelection
            || m_doPasteSelection || m_doRandomDist || m_doShowSettings || m_doShowCaveProps
            || m_doShowCosmicSettings || m_doTest
            || m_cavesListGoTo >= 0 || m_cavesListDup >= 0 || m_cavesListDel >= 0
            || (m_cavesListMoveFrom >= 0 && m_cavesListMoveTo >= 0)))
            stopSimulate(map, loadedFile, currentCaveIndex, false);

        if (m_doNewFile)
        {
            m_doNewFile = false;
            if (!checkUnsavedChanges(map, loadedFile, currentCaveIndex)) goto endFrame;
            loadedFile = Cave::File{};
            m_savedFilePath.clear();
            currentCaveIndex = 0;

            Cave::Data blankCave;
            blankCave.properties = defaultCaveProperties();
            const Cave::Properties originalProps = blankCave.properties;
            int sz = originalProps.width * originalProps.height;
            blankCave.tileData.assign(sz, 1);
            for (int y = 0; y < (int)originalProps.height; ++y)
                for (int x = 0; x < (int)originalProps.width; ++x)
                    if (x == 0 || y == 0 || x == (int)originalProps.width - 1 || y == (int)originalProps.height - 1)
                        blankCave.tileData[y * originalProps.width + x] = 5;
            loadedFile.caves.push_back(std::move(blankCave));

            game.setCaveProperties(originalProps);
            auto p = game.getCaveProperties();
            map.generateMap(&p, loadedFile.caves[0].tileData);
            map.setEditorMode();
            syncCaveBounds();
            clearUndoHistory();
            m_cavesListRename = -1;
            m_isDirty       = false;
            m_hasSelection  = false;
            caveCamera.setCentre(sf::Vector2f(caveCamera.getSize().x / 2.f, caveCamera.getSize().y / 2.f));
            lastPlacedX = -1; lastPlacedY = -1;
            updateTitle();
        }

        if (m_doOpenFile)
        {
            m_doOpenFile = false;
            if (!checkUnsavedChanges(map, loadedFile, currentCaveIndex)) goto endFrame;

            const char* filterPatterns[] = {"*.cav"};
            std::string openDefaultPath = (std::filesystem::path(getCavesDir()) / "").string();
            const char* openResult = tinyfd_openFileDialog("Open Cave File", openDefaultPath.c_str(), 1, filterPatterns, "Cave Files", 0);
            suppressEditorMouseAfterNativeDialog();
            if (openResult)
            {
                try
                {
                    std::string fullPath(openResult);
                    size_t sep = fullPath.find_last_of("/\\");
                    std::string dir  = (sep != std::string::npos) ? fullPath.substr(0, sep + 1) : "";
                    std::string name = (sep != std::string::npos) ? fullPath.substr(sep + 1)    : fullPath;

                    loadedFile       = Cave::File::loadFromFile(dir, name);
                    m_savedFilePath  = fullPath;
                    m_isDirty        = false;
                    clearUndoHistory();
                    m_cavesListRename = -1;
                    currentCaveIndex = 0;

                    if (!loadedFile.caves.empty())
                    {
                        const Cave::Data& caveData = loadedFile.caves[currentCaveIndex];
                        game.setCaveProperties(caveData.properties);
                        originalProps = caveData.properties;
                        auto p = game.getCaveProperties();
                        map.generateMap(&p, caveData.tileData, caveData.wells, caveData.portals, caveData.cosmics, caveData.genoms, caveData.hiveBubbles, caveData.waterUnders, caveData.trapFulls, caveData.elixirSurfaceUnders, caveData.quests, caveData.singerBands);
                        map.setEditorMode();
                        syncCaveBounds();
                        caveCamera.setCentre(sf::Vector2f(caveCamera.getSize().x / 2.f, caveCamera.getSize().y / 2.f));
                        lastPlacedX = -1; lastPlacedY = -1;
                        m_hasSelection = false;
                        updateTitle();
                    }
                }
                catch (const std::exception& e)
                {
                    tinyfd_messageBox("Error loading cave file", e.what(), "ok", "error", 1);
                }
            }
        }

        {
            int delta = m_doNextLevel ? 1 : m_doPrevLevel ? -1 : 0;
            m_doNextLevel = m_doPrevLevel = false;
            if (delta != 0 && !loadedFile.caves.empty())
            {
                int n = (int)loadedFile.caves.size();
                int newIndex = std::clamp(currentCaveIndex + delta, 0, n - 1);
                if (newIndex != currentCaveIndex)
                    loadCaveAt(newIndex);
            }
        }

        if (m_cavesListGoTo >= 0)
        {
            const int dest = m_cavesListGoTo;
            m_cavesListGoTo = -1;
            if (dest != currentCaveIndex)
                loadCaveAt(dest);
        }
        if (m_cavesListRenameCommit >= 0)
        {
            const int idx = m_cavesListRenameCommit;
            const std::string newName = std::move(m_cavesListRenameCommitName);
            m_cavesListRenameCommit = -1;
            m_cavesListRenameCommitName.clear();
            if (idx >= 0 && idx < (int)loadedFile.caves.size()
                && loadedFile.caves[idx].name != newName)
            {
                saveUndoSnapshot(map);
                loadedFile.caves[idx].name = newName;
                updateTitle();
            }
        }
        if (m_cavesListDup >= 0)
        {
            const int src = m_cavesListDup;
            m_cavesListDup = -1;
            m_cavesListRename = -1;
            if (src >= 0 && src < (int)loadedFile.caves.size())
            {
                saveUndoSnapshot(map);
                Cave::Data copy = loadedFile.caves[src];
                loadedFile.caves.insert(loadedFile.caves.begin() + src + 1, std::move(copy));
                if (currentCaveIndex > src)
                    ++currentCaveIndex;
                updateTitle();
            }
        }
        if (m_cavesListDel >= 0)
        {
            const int src = m_cavesListDel;
            m_cavesListDel = -1;
            m_cavesListRename = -1;
            if ((int)loadedFile.caves.size() <= 1)
            {
                tinyfd_messageBox("Remove Level",
                    "Cannot remove the last remaining level.",
                    "ok", "info", 1);
            }
            else if (src >= 0 && src < (int)loadedFile.caves.size())
            {
                char msg[288];
                if (loadedFile.caves[src].name.empty())
                {
                    std::snprintf(msg, sizeof(msg),
                        "Remove level %03d from this cave file?",
                        src + 1);
                }
                else
                {
                    std::snprintf(msg, sizeof(msg),
                        "Remove level %03d (%s) from this cave file?",
                        src + 1, loadedFile.caves[src].name.c_str());
                }
                if (tinyfd_messageBox("Remove Level", msg, "okcancel", "warning", 0) == 1)
                {
                    saveUndoSnapshot(map);
                    if (src == currentCaveIndex)
                    {
                        deleteLevel(map, loadedFile, currentCaveIndex);
                        originalProps = game.getCaveProperties();
                        m_hasSelection = false;
                        syncCaveBounds();
                        caveCamera.setCentre(sf::Vector2f(caveCamera.getSize().x / 2.f, caveCamera.getSize().y / 2.f));
                    }
                    else
                    {
                        loadedFile.caves.erase(loadedFile.caves.begin() + src);
                        if (src < currentCaveIndex)
                            --currentCaveIndex;
                    }
                    lastPlacedX = -1; lastPlacedY = -1;
                    updateTitle();
                }
            }
        }
        if (m_cavesListMoveFrom >= 0 && m_cavesListMoveTo >= 0)
        {
            const int from = m_cavesListMoveFrom;
            const int to = m_cavesListMoveTo;
            m_cavesListMoveFrom = m_cavesListMoveTo = -1;
            m_cavesListRename = -1;
            if (from != to)
            {
                saveUndoSnapshot(map);
                reorderCaves(loadedFile, currentCaveIndex, from, to);
                updateTitle();
            }
        }

        if (m_doShowCosmicSettings)
        {
            m_doShowCosmicSettings = false;
            syncCurrentCave(map, loadedFile, currentCaveIndex);
            EditorSnapshot preCosmic{ loadedFile.caves, currentCaveIndex, capturePreviewAnims(map) };
            Cave::Entity::Cosmic::Settings oldS = map.cosmicSettings();
            Cave::Entity::Cosmic::Settings s = oldS;
            bool trigger = false;
            Cave::editCosmicSettings(window, s, oldS, trigger);
            if (s != oldS)
            {
                m_undoStack.push_back(std::move(preCosmic));
                m_redoStack.clear();
                map.cosmicSettings() = s;
                m_isDirty = true;
                syncCurrentCave(map, loadedFile, currentCaveIndex);
                updateTitle();
            }
        }

        if (m_doShowCaveProps)
        {
            m_doShowCaveProps = false;
            syncCurrentCave(map, loadedFile, currentCaveIndex);
            EditorSnapshot preProps{ loadedFile.caves, currentCaveIndex, capturePreviewAnims(map) };
            bool trigger = false;
            Cave::Properties p = game.getCaveProperties();
            Cave::Properties oldP = p;
            int diamondCount = (int)std::count_if(map.caveEntities.begin(), map.caveEntities.end(),
                [](const Cave::Entity::Base& e) {
                    const auto t = e.getType();
                    return Cave::Entity::isDiamondTile(t) || t == Cave::Entity::Type::Ore;
                });
            Cave::editCaveProperties(window, p, p, diamondCount, trigger, m_developerMode, [&]()
            {
                game.setCaveProperties(p);
                shaderManager.update();

                rt.setView(rt.getDefaultView());
                rt.clear(sf::Color(20, 20, 20));

                // Draw toolbar background so it doesn't disappear (ImGui not running)
                sf::RectangleShape toolbarBg(sf::Vector2f((float)WIN_W, TOOLBAR_H));
                toolbarBg.setFillColor(sf::Color(212, 208, 200));
                rt.draw(toolbarBg);

                blitCavePreview(rt);

                sf::View panelRV = panelCamera.view();
                panelRV.setViewport(sf::FloatRect(sf::Vector2f(PANEL_VP_X, PANEL_VP_Y),
                                                   sf::Vector2f(PANEL_VP_W, PANEL_VP_H)));
                rt.setView(panelRV);
                rt.draw(editorPanel, shaderManager.currentShader());

                rt.setView(rt.getDefaultView());
                for (float y2 = VSB_EFF_Y; y2 < VSB_EFF_Y + VSB_EFF_H; y2 += SB_THICK)
                    { sbBgTile.setPosition({VSB_X, y2}); rt.draw(sbBgTile); }
                for (float x2 = HSB_EFF_X; x2 < HSB_EFF_X + HSB_EFF_W; x2 += SB_THICK)
                    { sbBgTile.setPosition({x2, HSB_Y}); rt.draw(sbBgTile); }
                rt.draw(sbCorner);
                rt.draw(vsbArrUp);   rt.draw(vsbArrDown);
                rt.draw(hsbArrLeft); rt.draw(hsbArrRight);
                rt.draw(vsbThumb);   rt.draw(hsbThumb);
                rt.display();

                Utils::presentPrescaled(window, rt, WIN_W, WIN_H);
                window.display();
            }, &settings.editableBorders);
            {
                game.setCaveProperties(p);
                map.applyRuntimeProperties(p);
                syncCurrentCave(map, loadedFile, currentCaveIndex);
                if (p.width != oldP.width || p.height != oldP.height
                    || p.plasmaGrowthSpeed != oldP.plasmaGrowthSpeed
                    || p.time != oldP.time || p.quota != oldP.quota
                    || p.diamondValue != oldP.diamondValue
                    || p.extraDiamondValue != oldP.extraDiamondValue
                    || p.amoebaGrowthSpeed != oldP.amoebaGrowthSpeed
                    || p.amoebaGrowthMax != oldP.amoebaGrowthMax
                    || p.planktonGrowthMax != oldP.planktonGrowthMax
                    || p.magicWallTime != oldP.magicWallTime
                    || p.hue != oldP.hue || p.sat != oldP.sat || p.lum != oldP.lum
                    || p.chumGrowthSpeed != oldP.chumGrowthSpeed
                    || p.lavaGrowthSpeed != oldP.lavaGrowthSpeed
                    || p.mossGrowthSpeed != oldP.mossGrowthSpeed
                    || p.roseFrequency != oldP.roseFrequency
                    || p.genomMutations != oldP.genomMutations
                    || p.filterEffect != oldP.filterEffect
                    || p.filterIntensity != oldP.filterIntensity
                    || p.unlimitedTime != oldP.unlimitedTime)
                {
                    m_undoStack.push_back(std::move(preProps));
                    m_redoStack.clear();
                    m_isDirty = true;
                }
                //if (p.width != oldP.width || p.height != oldP.height)
                //{
                //    // Snapshot current tiles
                //    std::vector<char> oldTiles(map.caveEntities.size());
                //    for (size_t i = 0; i < map.caveEntities.size(); ++i)
                //        oldTiles[i] = entityToTile(map.caveEntities[i]);

                //    int oW = (int)oldP.width,  oH = (int)oldP.height;
                //    int nW = (int)p.width,      nH = (int)p.height;

                //    // Inner dims (inside the solid-wall border)
                //    int oIW = oW - 2, oIH = oH - 2;
                //    int nIW = nW - 2, nIH = nH - 2;

                //    // Anchor offset: where old inner top-left lands in new inner space
                //    int anchorIdx = (int)settings.resizeAnchor;
                //    int anchorCol = anchorIdx % 3; // 0=left, 1=centre, 2=right
                //    int anchorRow = anchorIdx / 3; // 0=top,  1=middle, 2=bottom

                //    int ox = (anchorCol == 0) ? 0
                //           : (anchorCol == 1) ? (nIW - oIW) / 2
                //                              : (nIW - oIW);
                //    int oy = (anchorRow == 0) ? 0
                //           : (anchorRow == 1) ? (nIH - oIH) / 2
                //                              : (nIH - oIH);

                //    // Build new tile grid: border = solid wall (5), interior = dirt (1) default
                //    std::vector<char> newTiles((size_t)nW * (size_t)nH, 1);

                //    // Border
                //    for (int x = 0; x < nW; ++x) {
                //        newTiles[0       * nW + x] = 5;
                //        newTiles[(nH-1)  * nW + x] = 5;
                //    }
                //    for (int y = 0; y < nH; ++y) {
                //        newTiles[y * nW + 0]      = 5;
                //        newTiles[y * nW + (nW-1)] = 5;
                //    }

                //    // Copy old inner content into new inner region using anchor offset
                //    for (int iy = 0; iy < nIH; ++iy) {
                //        for (int ix = 0; ix < nIW; ++ix) {
                //            int srcX = ix - ox;
                //            int srcY = iy - oy;
                //            if (srcX >= 0 && srcX < oIW && srcY >= 0 && srcY < oIH)
                //                newTiles[(iy+1) * nW + (ix+1)] = oldTiles[(srcY+1) * oW + (srcX+1)];
                //        }
                //    }

                //    map.generateMap(&p, newTiles);
                //    map.setEditorMode();
                //}
                if (p.width != oldP.width || p.height != oldP.height)
                {
                    std::vector<char> newTiles(p.width * p.height, 1);
                    for (int y = 0; y < p.height; y++) {
                        for (int x = 0; x < p.width; x++) {
                            if (x == 0 || x == p.width - 1 || y == 0 || y == p.height - 1) {
                                newTiles[y * p.width + x] = entityTypeToTile(Cave::Entity::SolidWall().getType());
                            }
                            else {
                                newTiles[y * p.width + x] = entityTypeToTile(Cave::Entity::Dirt().getType());
                            }
                        }
                    }

                    int anchorIdx = (int)settings.resizeAnchor;
                    int anchorCol = anchorIdx % 3; // 0=left, 1=centre, 2=right
                    int anchorRow = anchorIdx / 3; // 0=top,  1=middle, 2=bottom

                    int oIW = (int)oldP.width - 2, oIH = (int)oldP.height - 2;
                    int nIW = (int)p.width    - 2, nIH = (int)p.height    - 2;
                    int copyW = std::min(oIW, nIW);
                    int copyH = std::min(oIH, nIH);

                    // Source start: which corner of the old inner region to read from
                    int srcX0 = (anchorCol == 0) ? 0 : (anchorCol == 1) ? std::max(0, (oIW - nIW) / 2) : std::max(0, oIW - nIW);
                    int srcY0 = (anchorRow == 0) ? 0 : (anchorRow == 1) ? std::max(0, (oIH - nIH) / 2) : std::max(0, oIH - nIH);

                    // Destination start: which corner of the new inner region to write to
                    int dstX0 = (anchorCol == 0) ? 0 : (anchorCol == 1) ? std::max(0, (nIW - oIW) / 2) : std::max(0, nIW - oIW);
                    int dstY0 = (anchorRow == 0) ? 0 : (anchorRow == 1) ? std::max(0, (nIH - oIH) / 2) : std::max(0, nIH - oIH);

                    std::vector<Cave::WellRecord> newWells;
                    std::vector<Cave::PortalRecord> newPortals;
                    std::vector<Cave::CosmicRecord> newCosmics;
                    std::vector<Cave::GenomRecord> newGenoms;
                    std::vector<Cave::HiveBubbleRecord> newHiveBubbles;
                    std::vector<Cave::HiveBubbleRecord> newWaterUnders;
                    std::vector<Cave::HiveBubbleRecord> newElixirSurfaceUnders;
                    std::vector<Cave::TrapFullRecord> newTrapFulls;
                    std::vector<Cave::PortalRecord> newQuests;
                    std::vector<Cave::PortalRecord> newSingerBands;
                    for (int cy = 0; cy < copyH; cy++) {
                        for (int cx = 0; cx < copyW; cx++) {
                            int srcIdx = (srcY0 + cy + 1) * (int)oldP.width + (srcX0 + cx + 1);
                            int dstIdx = (dstY0 + cy + 1) * (int)p.width    + (dstX0 + cx + 1);
                            newTiles[dstIdx] = entityToTile(map.caveEntities[srcIdx]);
                            if (map.caveEntities[srcIdx].getType() == Cave::Entity::Type::Well) {
                                Cave::WellRecord rec;
                                rec.index = static_cast<uint16_t>(dstIdx);
                                rec.packed = map.caveEntities[srcIdx].targetIndex;
                                newWells.push_back(rec);
                            }
                            if (map.caveEntities[srcIdx].getType() == Cave::Entity::Type::Questo
                                && Cave::Entity::Questo::kind(map.caveEntities[srcIdx]) != Cave::Entity::Questo::KIND_NONE) {
                                Cave::PortalRecord rec;
                                rec.index = static_cast<uint16_t>(dstIdx);
                                rec.packed = map.caveEntities[srcIdx].homeIndex;
                                newQuests.push_back(rec);
                            }
                            {
                                const auto srcType = map.caveEntities[srcIdx].getType();
                                if ((srcType == Cave::Entity::Type::Singer
                                    || srcType == Cave::Entity::Type::SingerDoor
                                    || srcType == Cave::Entity::Type::SingerBlock)
                                    && Cave::Entity::singerPersistPacked(map.caveEntities[srcIdx]) != 0) {
                                    Cave::PortalRecord rec;
                                    rec.index = static_cast<uint16_t>(dstIdx);
                                    rec.packed = Cave::Entity::singerPersistPacked(map.caveEntities[srcIdx]);
                                    newSingerBands.push_back(rec);
                                }
                            }
                            if (map.caveEntities[srcIdx].getType() == Cave::Entity::Type::Portal) {
                                Cave::PortalRecord rec;
                                rec.index = static_cast<uint16_t>(dstIdx);
                                rec.packed = map.caveEntities[srcIdx].targetIndex;
                                newPortals.push_back(rec);
                            }
                            if (map.caveEntities[srcIdx].getType() == Cave::Entity::Type::Singularity) {
                                Cave::CosmicRecord rec;
                                rec.index = static_cast<uint16_t>(dstIdx);
                                rec.settings = map.cosmicSettings();
                                newCosmics.push_back(rec);
                            }
                            {
                                const auto srcType = map.caveEntities[srcIdx].getType();
                                if (srcType == Cave::Entity::Type::Genom
                                    || srcType == Cave::Entity::Type::GenomEgg
                                    || srcType == Cave::Entity::Type::Fish) {
                                    Cave::GenomRecord rec;
                                    rec.index = static_cast<uint16_t>(dstIdx);
                                    rec.packed = map.caveEntities[srcIdx].spawnCredit;
                                    newGenoms.push_back(rec);
                                }
                                if (srcType == Cave::Entity::Type::TrapFull
                                    || srcType == Cave::Entity::Type::TrapFilling) {
                                    Cave::TrapFullRecord rec;
                                    rec.index = static_cast<uint16_t>(dstIdx);
                                    const int facing = static_cast<int>(map.caveEntities[srcIdx].direction);
                                    rec.packed = (map.caveEntities[srcIdx].spawnCredit & 0xFFFF)
                                        | ((facing & 0xFF) << 16);
                                    rec.look = map.caveEntities[srcIdx].extra;
                                    newTrapFulls.push_back(rec);
                                }
                            }
                            if (map.isHiveBubbled(srcIdx)) {
                                Cave::HiveBubbleRecord rec;
                                rec.index = static_cast<uint16_t>(dstIdx);
                                newHiveBubbles.push_back(rec);
                            }
                            if (map.isWaterCell(srcIdx)
                                && map.caveEntities[srcIdx].getType() != Cave::Entity::Type::Water) {
                                Cave::HiveBubbleRecord rec;
                                rec.index = static_cast<uint16_t>(dstIdx);
                                newWaterUnders.push_back(rec);
                            }
                            if (map.isElixirSurfaceUnder(srcIdx)
                                && map.caveEntities[srcIdx].getType() != Cave::Entity::Type::Elixir) {
                                Cave::HiveBubbleRecord rec;
                                rec.index = static_cast<uint16_t>(dstIdx);
                                newElixirSurfaceUnders.push_back(rec);
                            }
                        }
                    }

                    map.generateMap(&p, newTiles, newWells, newPortals, newCosmics, newGenoms, newHiveBubbles, newWaterUnders, newTrapFulls, newElixirSurfaceUnders, newQuests, newSingerBands);
                    map.setEditorMode();
                    syncCaveBounds();
                }
            }
        }

        if (m_doShowSettings)
        {
            m_doShowSettings = false;
            bool trigger = false;
            Cave::editCaveSettings(window, settings, trigger, m_developerMode);
        }

        if (m_doUndo)
        {
            m_doUndo = false;
            if (m_simulating)
                stopSimulate(map, loadedFile, currentCaveIndex, true);
            else if (!m_undoStack.empty())
            {
                syncCurrentCave(map, loadedFile, currentCaveIndex);
                m_redoStack.push_back({ loadedFile.caves, currentCaveIndex, capturePreviewAnims(map) });
                EditorSnapshot snap = std::move(m_undoStack.back());
                m_undoStack.pop_back();
                applyEditorSnapshot(snap, map, loadedFile, currentCaveIndex);
                originalProps = game.getCaveProperties();
                syncCaveBounds();
                lastPlacedX = -1; lastPlacedY = -1;
                m_hasSelection = false;
                updateTitle();
            }
        }
        if (m_doRedo)
        {
            m_doRedo = false;
            if (m_simulating)
                stopSimulate(map, loadedFile, currentCaveIndex, true);
            else if (!m_redoStack.empty())
            {
                syncCurrentCave(map, loadedFile, currentCaveIndex);
                m_undoStack.push_back({ loadedFile.caves, currentCaveIndex, capturePreviewAnims(map) });
                EditorSnapshot snap = std::move(m_redoStack.back());
                m_redoStack.pop_back();
                applyEditorSnapshot(snap, map, loadedFile, currentCaveIndex);
                originalProps = game.getCaveProperties();
                syncCaveBounds();
                lastPlacedX = -1; lastPlacedY = -1;
                m_hasSelection = false;
                updateTitle();
            }
        }
        if (m_doClearLevel)
        {
            m_doClearLevel = false;
            char msg[96];
            std::snprintf(msg, sizeof(msg),
                "Clear level %03d?\nAll tiles will be reset to a blank cave.",
                currentCaveIndex + 1);
            if (tinyfd_messageBox("Clear Level", msg, "okcancel", "warning", 0) == 1)
            {
                saveUndoSnapshot(map);
                clearLevel(map);
                syncCaveBounds();
            }
        }
        if (m_doCopyLevel)    { m_doCopyLevel    = false; copyLevel(map);  }
        if (m_doPasteLevel)
        {
            m_doPasteLevel = false;
            saveUndoSnapshot(map);
            pasteLevel(map);
            originalProps = game.getCaveProperties();
            syncCurrentCave(map, loadedFile, currentCaveIndex);
            syncCaveBounds();
        }
        if (m_doCopySelection) { m_doCopySelection = false; copySelection(map); }
        if (m_doPasteSelection)
        {
            m_doPasteSelection = false;
            pasteSelection(map, editorPanel.getMouseTileX(), editorPanel.getMouseTileY());
        }
        if (m_doInsertLevel)
        {
            m_doInsertLevel = false;
            saveUndoSnapshot(map);
            insertLevel(map, loadedFile, currentCaveIndex);
            m_hasSelection = false;
            updateTitle();
            syncCaveBounds();
        }
        if (m_doDeleteLevel)
        {
            m_doDeleteLevel = false;
            if ((int)loadedFile.caves.size() <= 1)
            {
                tinyfd_messageBox("Remove Level",
                    "Cannot remove the last remaining level.",
                    "ok", "info", 1);
            }
            else
            {
                char msg[96];
                std::snprintf(msg, sizeof(msg),
                    "Remove level %03d from this cave file?",
                    currentCaveIndex + 1);
                if (tinyfd_messageBox("Remove Level", msg, "okcancel", "warning", 0) == 1)
                {
                    saveUndoSnapshot(map);
                    deleteLevel(map, loadedFile, currentCaveIndex);
                    originalProps = game.getCaveProperties();
                    m_hasSelection = false;
                    updateTitle();
                    syncCaveBounds();
                }
            }
        }
        if (m_doSaveFile)     { m_doSaveFile     = false; saveFile(map, loadedFile, currentCaveIndex);    updateTitle(); }
        if (m_doSaveFileAs)   { m_doSaveFileAs   = false; saveFileAs(map, loadedFile, currentCaveIndex); updateTitle(); }
        if (m_doTest)
        {
            m_doTest = false;
            syncCurrentCave(map, loadedFile, currentCaveIndex);
            // Same missing-door warnings as File?Save (all caves in the file).
            checkSaveWarnings(loadedFile);
            saveFile(map, loadedFile, currentCaveIndex, false);
            updateTitle();

            if (!m_savedFilePath.empty())
            {
                size_t sep = m_savedFilePath.find_last_of("/\\");
                std::string caveFilename = (sep != std::string::npos)
                    ? m_savedFilePath.substr(sep + 1)
                    : m_savedFilePath;

                std::string args =
                    " --editor-mode"
                    " --cave=\"" + caveFilename + "\""
                    " --start=" + std::to_string(currentCaveIndex + 1) +
                    (m_developerMode ? " --developer" : "");

#ifdef _WIN32
                {
                    char exePath[MAX_PATH] = {};
                    GetModuleFileNameA(nullptr, exePath, MAX_PATH);
                    std::string exeDir(exePath);
                    size_t lastSep = exeDir.find_last_of("\\/");
                    if (lastSep != std::string::npos) exeDir = exeDir.substr(0, lastSep + 1);
                    std::string gamePath = exeDir + "DiggingJim.exe";

                    if (IsZoomed(window.getNativeHandle()))
                        args += " --fullscreen";

                    std::string cmdLine = "DiggingJim.exe" + args;
                    std::vector<char> cmdBuf(cmdLine.begin(), cmdLine.end());
                    cmdBuf.push_back('\0');

                    STARTUPINFOA si = {};
                    si.cb = sizeof(si);
                    PROCESS_INFORMATION pi = {};

                    if (CreateProcessA(gamePath.c_str(), cmdBuf.data(), nullptr, nullptr, FALSE, 0, nullptr, exeDir.c_str(), &si, &pi))
                    {
                        HWND editorHwnd = static_cast<HWND>(window.getNativeHandle());
                        const bool wasZoomed = editorHwnd && IsZoomed(editorHwnd);
                        window.setVisible(false);
                        if (editorHwnd)
                            ShowWindow(editorHwnd, SW_HIDE);

                        // Keep the editor responsive and avoid a "stuck" restore after
                        // the game exits (INFINITE wait without a message pump).
                        while (WaitForSingleObject(pi.hProcess, 50) == WAIT_TIMEOUT) {
                            MSG msg;
                            while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
                                TranslateMessage(&msg);
                                DispatchMessageA(&msg);
                            }
                            while (const std::optional event = window.pollEvent()) {
                                (void)event;
                            }
                        }
                        CloseHandle(pi.hProcess);
                        CloseHandle(pi.hThread);

                        AllowSetForegroundWindow(ASFW_ANY);
                        if (editorHwnd) {
                            ShowWindow(editorHwnd, wasZoomed ? SW_SHOWMAXIMIZED : SW_SHOW);
                            SetForegroundWindow(editorHwnd);
                            BringWindowToTop(editorHwnd);
                        }
                        window.setVisible(true);
                    }
                    else
                    {
                        std::string errMsg = "Could not launch DiggingJim.\nLooked for: " + gamePath;
                        tinyfd_messageBox("Test Error", errMsg.c_str(), "ok", "error", 1);
                    }
                }
#elif defined(__APPLE__) || defined(__linux__)
                {
                    // Use fork/exec to pass arguments directly ? avoids shell quoting
                    // issues with spaces in filenames that std::system() cannot handle.
                    std::string caveArg  = "--cave=" + caveFilename;
                    std::string startArg = "--start=" + std::to_string(currentCaveIndex + 1);
                    std::vector<const char*> argvVec = {
                        "./DiggingJim",
                        "--editor-mode",
                        caveArg.c_str(),
                        startArg.c_str(),
                    };
                    if (m_developerMode) argvVec.push_back("--developer");
                    argvVec.push_back(nullptr);
                    const char** argv = argvVec.data();
                    pid_t pid = fork();
                    if (pid == 0)
                    {
                        execvp("./DiggingJim", const_cast<char* const*>(argv));
                        _exit(1);
                    }
                    else if (pid > 0)
                    {
                        window.setVisible(false);
                        int status;
                        waitpid(pid, &status, 0);
                        window.setVisible(true);
                    }
                }
#endif
            }
        }
        if (m_doExit)
        {
            m_doExit = false;
            // Same Keep-Simulate-changes dialog as stopping Simulate (Cancel aborts exit).
            if (m_simulating)
            {
                stopSimulate(map, loadedFile, currentCaveIndex, true);
                if (m_simulating)
                    goto endFrame;
            }
            if (!checkUnsavedChanges(map, loadedFile, currentCaveIndex))
                goto endFrame;
            window.close();
        }
        if (m_doRandomDist)
        {
            m_doRandomDist = false;
            Cave::Entity::Base entity = editorPanel.getSelectedEntity();
            auto t = entity.getType();
            if (t != Cave::Entity::Type::StartDoor && t != Cave::Entity::Type::ExitDoor
                && t != Cave::Entity::Type::Portal && !Cave::Entity::isCosmic(t))
            {
                int x0 = paintMin(), y0 = paintMin();
                int x1 = paintMaxX(map.width), y1 = paintMaxY(map.height);
                if (t == Cave::Entity::Type::Charger)
                {
                    x0 = 2; y0 = 2; x1 = map.width - 3; y1 = map.height - 3;
                }
                if (m_hasSelection)
                {
                    const int margin = (t == Cave::Entity::Type::Charger) ? 2 : paintMin();
                    x0 = std::max(margin, m_selX0);
                    y0 = std::max(margin, m_selY0);
                    x1 = std::min(map.width  - 1 - margin, m_selX1);
                    y1 = std::min(map.height - 1 - margin, m_selY1);
                }
                if (x0 <= x1 && y0 <= y1)
                {
                saveUndoSnapshot(map);
                std::mt19937 rng(std::random_device{}());
                std::uniform_int_distribution<int> distX(x0, x1);
                std::uniform_int_distribution<int> distY(y0, y1);
                for (uint32_t i = 0; i < settings.randomDistBlocks; ++i)
                {
                    int tx = distX(rng);
                    int ty = distY(rng);
                    map.placeEntity(ty * map.width + tx, entity);
                }
                }
            }
        }

        endFrame:
        {
            Utils::presentPrescaled(window, rt, WIN_W, WIN_H);
            ImGui::SFML::Render(window);
            window.display();
            if (!startupShown)
            {
                maximizeWindow();
                window.setVisible(true);
                startupShown = true;
            }
        }
    }

    ImGui::SFML::Shutdown();
    return true;
}
