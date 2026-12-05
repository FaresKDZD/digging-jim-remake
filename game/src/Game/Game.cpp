#include "Game/Game.h"
#include "Shader/Shader.h"
#include "HUD/Developer/PositionDisplay.h"
#include "HUD/Developer/FPSCounter.h"
#include "HUD/Developer/CameraCenter.h"
#include "HUD/Level/Panel.h"
#include "HUD/Level/InventoryMenu.h"
#include "HUD/Level/PauseMenu.h"
#include "HUD/MainMenu/MainMenu.h"
#include "Survival/World.h"
#include "Survival/Menu.h"

#include "Cave/Map/Map.h"
#include "Cave/Manager/Manager.h"
#include "Utils/Random.h"
#include "Utils/Prescale.h"
#include "Net/Session.h"
#include <chrono>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <filesystem>
#include "Utils/Counter.h"
#ifdef _WIN32
#include <windows.h>
#endif

#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>

#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <cctype>
#include <system_error>
#ifdef _WIN32
#include <cwchar>
#endif

namespace {

#ifdef _WIN32
WNDPROC g_prevWndProc = nullptr;
bool g_appActive = true;

bool isSmallWindow(HWND hwnd, int maxW, int maxH) {
    RECT rc{};
    if (!GetWindowRect(hwnd, &rc)) return false;
    return (rc.right - rc.left) < maxW && (rc.bottom - rc.top) < maxH;
}

bool isShellOverlayWindow(HWND hwnd) {
    if (!hwnd) return true;
    wchar_t cls[256]{};
    if (GetClassNameW(hwnd, cls, 256) <= 0) return false;

    static const wchar_t* kAlwaysOverlay[] = {
        L"ForegroundStaging",
        L"DummyDWMListenerWindow",
        L"NativeHWNDHost",
        L"Xaml_WindowedPopupClass",
        L"Windows.Internal.Shell.TabProxyWindow",
        L"Windows.UI.Input.InputSite.WindowClass",
        L"Windows.UI.Composition.DesktopWindowContentBridge",
        L"Shell_TrayWnd",
        L"Shell_SecondaryTrayWnd",
        L"NotifyIconOverflowWindow",
        L"CiceroUIWndFrame",
        L"IME",
        L"MSCTFIME UI",
        L"tooltips_class32",
        L"ToolTips_Class32",
        L"SysShadow",
        L"Auto-Suggest Dropdown",
        L"OfficeTooltip",
        L"Shell_InputSwitchTopLevelWindow",
        L"InputSwitcher_WinUIDesktopWin32Window",
        L"TaskListThumbnailWnd",
        L"TaskListOverlayWnd",
        L"TopLevelWindowForOverflowXamlIsland",
        L"ApplicationManager_DesktopShellWindow",
        L"#32768",
        L"GDI+ Hook Window Class",
        L"OleMainThreadWndClass",
        L"MultitaskingViewFrame",
        L"XamlExplorerHostIslandWindow",
        L"Windows.UI.Core.CoreWindow",
    };
    for (const wchar_t* name : kAlwaysOverlay) {
        if (_wcsicmp(cls, name) == 0) return true;
    }
    if (wcsncmp(cls, L"ATL:", 4) == 0) return true;

    const LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    if (ex & WS_EX_NOACTIVATE) return true;
    if ((ex & WS_EX_TOOLWINDOW) && isSmallWindow(hwnd, 900, 600)) return true;
    if ((ex & WS_EX_TOPMOST) && !(style & WS_CAPTION) && isSmallWindow(hwnd, 900, 600))
        return true;
    return false;
}

LRESULT CALLBACK gameWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_ACTIVATEAPP:
        g_appActive = (wParam != FALSE);
        if (g_appActive)
            LockSetForegroundWindow(LSFW_LOCK);
        break;
    default:
        break;
    }
    if (g_prevWndProc)
        return CallWindowProc(g_prevWndProc, hWnd, msg, wParam, lParam);
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

bool shouldAcceptGameplayInput(HWND gameHwnd) {
    if (!gameHwnd) return true;
    if (IsIconic(gameHwnd)) return false;

    // Real Alt+Tab / click-away is WM_ACTIVATEAPP, not a toast stealing WM_KILLFOCUS.
    if (g_appActive) return true;

    HWND fg = GetForegroundWindow();
    if (!fg || fg == gameHwnd) return true;
    if (GetAncestor(fg, GA_ROOTOWNER) == gameHwnd) return true;

    DWORD fgPid = 0;
    GetWindowThreadProcessId(fg, &fgPid);
    if (fgPid == GetCurrentProcessId()) return true;
    // Toast / task-switcher overlays still deactivate the app; keep playing.
    if (isShellOverlayWindow(fg)) return true;
    return false;
}
#else
bool shouldAcceptGameplayInput(const sf::Window& window) {
    return window.hasFocus();
}
#endif

}

// ----------------------------------------------------------------------------------
// Construction
// ----------------------------------------------------------------------------------

Game::Game() :
    m_collected(0),
    m_caveNumber(INITIAL_CAVE),
    m_caveCount(0),
    m_lives(INITIAL_LIVES),
    m_extraLifeThreshold(EXTRA_LIFE_SCORE_STEP),
    m_time(0),
    m_score(0),
    m_gameIsPaused(false),
    m_quitConfirmOpen(false),
    m_caveFileIndex(0),
    m_chosenCaveNumber(INITIAL_CAVE)
{
    m_settings = loadGameOptionsFromFile(SETTINGS_FILE);
};

// ----------------------------------------------------------------------------------
// Handle signals and updates
// ----------------------------------------------------------------------------------

void Game::sendSignal(const GameSignal& signal) {
    if (signal == GameSignal::OpenQuitConfirm) {
        if (m_gameState != GameState::MainMenu) {
            m_quitConfirmOpen = true;
            m_gameIsPaused = true;
        }
        return;
    }
    if (signal == GameSignal::CloseQuitConfirm) {
        m_quitConfirmOpen = false;
        m_gameIsPaused = false;
        return;
    }

    const GameState previousState = m_gameState;
    if (signal == GameSignal::GotoMainMenu) {
        m_quitConfirmOpen = false;
        m_gameIsPaused = false;
        m_net.setPlaying(false);
        m_net.leave();
    }

    switch (m_gameState) {
    case GameState::MainMenu: handleMainMenu(signal); break;
    case GameState::CaveLoad: handleCaveLoad(signal); break;
    case GameState::CavePlay: handleCavePlay(signal); break;
    case GameState::CavePass: handleCavePass(signal); break;
    case GameState::CaveFail: handleCaveFail(signal); break;
    case GameState::GameDone: handleGameDone(signal); break;
    case GameState::GameOver: handleGameOver(signal); break;
    }

    // Always leave the cave after Quit, even if death/respawn already changed state.
    if (signal == GameSignal::GotoMainMenu) {
        if (m_editorMode) {
            m_closeWindow = true;
            return;
        }
        m_gameState = GameState::MainMenu;
        m_caveActive = false;
        m_revealCaveHUD = false;
        m_makeHUDDisappear = true;
        m_exitedFromCave = true;
        soundManager.stop(Sound::Effect::Amoeba);
        soundManager.stop(Sound::Effect::MagicWall);
        soundManager.fadeOut(Sound::Effect::Agent);
        soundManager.fadeOut(Sound::Effect::Puppeteer);
        soundManager.fadeOut(Sound::Effect::Quasar);
        soundManager.fadeOut(Sound::Effect::Sentinel);
        if (previousState == GameState::GameDone || previousState == GameState::GameOver)
            setCaveNumber(m_chosenCaveNumber);
    }
}

void Game::handleMainMenu(const GameSignal& signal) {
    switch (signal) {
    case GameSignal::PlayGame:
        if (m_settings.setRefreshRateOnStart) setRefreshrate();
        resetGame();
        m_chosenCaveNumber = getCaveNumber();
        m_gameState = GameState::CaveLoad;
        m_revealCaveHUD = true;
        break;
    case GameSignal::PlayMultiplayer:
        if (m_settings.setRefreshRateOnStart) setRefreshrate();
        resetGame();
        m_chosenCaveNumber = getCaveNumber();
        m_gameState = GameState::CaveLoad;
        m_revealCaveHUD = true;
        break;
    case GameSignal::PreviousCave:
        cheatMode() ?
            decrementCaveNumber(1) :
            decrementCaveNumber(5);
        break;
    case GameSignal::NextCave:
        if (cheatMode()) incrementCaveNumber(1);
        else if (m_caveNumber == 1 && m_caveCount >= 5) incrementCaveNumber(4);
        else if (m_caveNumber < m_caveCount - 5) incrementCaveNumber(5);
        break;
    case GameSignal::StartMusic:
        if (m_settings.audio) soundManager.playMusic(Sound::Music::MainMenu);
        break;
    case GameSignal::StopMusic:
        soundManager.stopMusic();
        break;
    case GameSignal::SetRefreshRate:
        setRefreshrate();
        break;
    case GameSignal::ExitGame:
        m_closeWindow = true;
        break;
    default:
        break;
    }
}

void Game::handleCaveLoad(const GameSignal& signal) {
    switch (signal) {
    case GameSignal::CaveBegin:
        m_caveActive = true;
        break;

    case GameSignal::CaveStart:
        m_gameState = GameState::CavePlay;
        m_time = initialCaveTime();
        break;

    case GameSignal::CaveCheckpointResume:
        // Emerald reload finished uncover — keep restored collected/score/time.
        m_gameState = GameState::CavePlay;
        m_gameIsPaused = false;
        m_quitConfirmOpen = false;
        soundManager.fadeOut(Sound::Effect::Agent);
        soundManager.fadeOut(Sound::Effect::Puppeteer);
        soundManager.fadeOut(Sound::Effect::Quasar);
        soundManager.fadeOut(Sound::Effect::Sentinel);
        break;

    case GameSignal::CaveLoad:
        resetCaveState();
        break;

    case GameSignal::GameCompleted:
        m_gameState = GameState::GameDone;
        m_caveActive = false;
        break;

    case GameSignal::GotoMainMenu:
        if (m_editorMode) { m_closeWindow = true; break; }
        m_gameState = GameState::MainMenu;
        m_caveActive = false;
        m_revealCaveHUD = false;
        m_makeHUDDisappear = true;
        m_exitedFromCave = true;
        break;

    default:
        break;
    }
}

void Game::handleCavePlay(const GameSignal& signal) {
    switch (signal) {
    case GameSignal::CaveLoad:
        resetCaveState();
        break;

    case GameSignal::CavePass:
        m_gameState = GameState::CavePass;
        break;

    case GameSignal::CaveFail:
        m_gameState = GameState::CaveFail;
        break;

    case GameSignal::CollectDiamond:
        m_score += getDiamondValue();
        m_collected++;
        break;

    case GameSignal::CollectRuby:
        m_score += 100;
        break;

    case GameSignal::CaveCheckpointResume:
        m_gameState = GameState::CavePlay;
        m_gameIsPaused = false;
        m_quitConfirmOpen = false;
        soundManager.fadeOut(Sound::Effect::Agent);
        soundManager.fadeOut(Sound::Effect::Puppeteer);
        soundManager.fadeOut(Sound::Effect::Quasar);
        soundManager.fadeOut(Sound::Effect::Sentinel);
        break;

    case GameSignal::CavePause:
        m_gameIsPaused = true;
        break;

    case GameSignal::CaveUnpause:
        m_gameIsPaused = false;
        break;

    case GameSignal::GameCompleted:
        m_gameState = GameState::GameDone;
        m_caveActive = false;
        break;

    case GameSignal::GotoMainMenu:
        if (m_editorMode) { m_closeWindow = true; break; }
        m_gameState = GameState::MainMenu;
        m_caveActive = false;
        m_revealCaveHUD = false;
        m_makeHUDDisappear = true;
        m_exitedFromCave = true;
        soundManager.stop(Sound::Effect::Amoeba);
        soundManager.stop(Sound::Effect::MagicWall);
        soundManager.fadeOut(Sound::Effect::Agent);
        soundManager.fadeOut(Sound::Effect::Puppeteer);
        soundManager.fadeOut(Sound::Effect::Quasar);
        soundManager.fadeOut(Sound::Effect::Sentinel);
        break;

    default:
        break;
    }
}

void Game::handleCavePass(const GameSignal& signal) {
    switch (signal) {
    case GameSignal::CaveLoad:
        nextCave();
        if (m_gameState != GameState::GameDone) resetCaveState();
        break;

    case GameSignal::GameCompleted:
        m_gameState = GameState::GameDone;
        m_caveActive = false;
        break;

    case GameSignal::GotoMainMenu:
        if (m_editorMode) { m_closeWindow = true; break; }
        m_gameState = GameState::MainMenu;
        m_caveActive = false;
        m_revealCaveHUD = false;
        m_makeHUDDisappear = true;
        soundManager.stop(Sound::Effect::Amoeba);
        soundManager.stop(Sound::Effect::MagicWall);
        soundManager.fadeOut(Sound::Effect::Agent);
        soundManager.fadeOut(Sound::Effect::Puppeteer);
        soundManager.fadeOut(Sound::Effect::Quasar);
        soundManager.fadeOut(Sound::Effect::Sentinel);
        break;

    default:
        break;
    }
}

void Game::handleCaveFail(const GameSignal& signal) {
    switch (signal) {
    case GameSignal::CaveLoad:
        m_lives--;
        if (m_lives == 0) {
            m_gameState = GameState::GameOver;
            m_caveActive = false;
            m_revealCaveHUD = false;
            if (m_survivalMode)
                m_exitedFromCave = true;
            break;
        }
        resetCaveState();
        break;

    case GameSignal::CaveCheckpointResume:
        m_gameState = GameState::CavePlay;
        m_gameIsPaused = false;
        m_quitConfirmOpen = false;
        soundManager.fadeOut(Sound::Effect::Agent);
        soundManager.fadeOut(Sound::Effect::Puppeteer);
        soundManager.fadeOut(Sound::Effect::Quasar);
        soundManager.fadeOut(Sound::Effect::Sentinel);
        break;

    case GameSignal::GotoMainMenu:
        if (m_editorMode) { m_closeWindow = true; break; }
        m_gameState = GameState::MainMenu;
        m_caveActive = false;
        m_revealCaveHUD = false;
        m_makeHUDDisappear = true;
        m_exitedFromCave = true;
        soundManager.stop(Sound::Effect::Amoeba);
        soundManager.stop(Sound::Effect::MagicWall);
        soundManager.fadeOut(Sound::Effect::Agent);
        soundManager.fadeOut(Sound::Effect::Puppeteer);
        soundManager.fadeOut(Sound::Effect::Quasar);
        soundManager.fadeOut(Sound::Effect::Sentinel);
        break;

    default:
        break;
    }
}

void Game::handleGameDone(const GameSignal& signal) {
    m_caveActive = false;
    if (signal == GameSignal::GotoMainMenu) {
        if (m_editorMode) { m_closeWindow = true; return; }
        m_gameState = GameState::MainMenu;
        m_revealCaveHUD = false;
        m_makeHUDDisappear = true;
        setCaveNumber(m_chosenCaveNumber);
    }
}

void Game::handleGameOver(const GameSignal& signal) {
    m_caveActive = false;
    if (signal == GameSignal::GotoMainMenu) {
        if (m_editorMode) { m_closeWindow = true; return; }
        m_gameState = GameState::MainMenu;
        m_revealCaveHUD = false;
        setCaveNumber(m_chosenCaveNumber);
    }
}

bool Game::run(const std::string& caveFile, int startCave, bool editorMode, bool fullscreen, bool developerMode) {
    m_editorMode       = editorMode;
    m_editorFullscreen = fullscreen;
    m_developerMode    = developerMode;
    if (editorMode)
    {
        m_editorCaveFile  = caveFile;
        m_editorStartCave = startCave;
    }
    try {
        mainGameLoop();
        return true;
    }
    catch (const std::exception& e) {
        m_lastError = e.what();
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return false;
    }
}

bool Game::runSurvival(bool fullscreen) {
    m_survivalMode = true;
    m_editorMode = false;
    m_editorFullscreen = fullscreen;
    m_developerMode = false;
    try {
        mainGameLoop();
        return true;
    }
    catch (const std::exception& e) {
        m_lastError = e.what();
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return false;
    }
}

void Game::clearExitedFromCave() {
    m_exitedFromCave = false;
}

void Game::mainGameLoop() {

    const std::string windowTitle = m_survivalMode ? "Digjim Survival" : APPLICATION_NAME;

    // Borderless windowed (not exclusive Fullscreen): fills the screen like before,
    // but avoids the white mode-switch flash and blank screen-capture surfaces.
    if (m_editorFullscreen) {
        const sf::VideoMode desk = sf::VideoMode::getDesktopMode();
        // +1 height keeps Windows on the compositor path; exact desktop size can be
        // promoted to exclusive fullscreen and break recording/capture.
        sf::Vector2u size = desk.size;
        size.y += 1;
        window = sf::RenderWindow(sf::VideoMode(size, desk.bitsPerPixel), windowTitle,
            sf::Style::None, sf::State::Windowed);
        window.setPosition({ 0, 0 });
    }
    else {
        window = sf::RenderWindow(sf::VideoMode({ SCREEN_WIDTH, SCREEN_HEIGHT }), windowTitle);
    }
    window.setVisible(false);
    setRefreshrate();
    window.setMouseCursorVisible(false);
#ifdef _WIN32
    HWND gameHwnd = static_cast<HWND>(window.getNativeHandle());
    if (gameHwnd) {
        ShowWindow(gameHwnd, SW_HIDE);
        g_prevWndProc = reinterpret_cast<WNDPROC>(
            SetWindowLongPtr(gameHwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(gameWndProc)));
        g_appActive = true;
        LockSetForegroundWindow(LSFW_LOCK);
    }
#endif

    imageManager.loadAllImages();
    soundManager.loadAllSounds();

    Shader::Shader shaderManager(this);
    Cave::Map map(this);
    Cave::Manager caveManager(this);

    HUD::MainMenu::MainMenu mainMenu(this);
    HUD::Level::Panel levelPanel(this);
    HUD::Level::InventoryMenu inventoryMenu(this);
    HUD::Level::PauseMenu pauseMenu(this);
    HUD::Developer::PositionDisplay jimPositionDisplay;
    HUD::Developer::PositionDisplay cameraPositionDisplay;
    HUD::Developer::PositionDisplay cameraOffsetDisplay;
    HUD::Developer::FPSCounter fpsCounter;
    HUD::Developer::CameraCenter cameraCenter;

    std::unique_ptr<Survival::World> survivalWorld;
    Survival::Menu survivalMenu(this);
    bool survivalImGuiInit = false;

    if (m_editorMode || m_survivalMode) { mainMenu.toggleMainMenuHidden(true); }

    shaderManager.loadAllShaders();
    if (!m_survivalMode) {
        caveManager.load();
        m_caveFilenames = caveManager.getCaveFiles();
        setCaveDoorLookup([&caveManager](int fileIndex, int caveNumber) {
            const auto doors = caveManager.countDoors(fileIndex, caveNumber);
            return DoorCount{ doors.start, doors.exit };
        });
    }

    levelPanel.load();
    inventoryMenu.load();
    pauseMenu.load();
    if (!m_survivalMode)
        mainMenu.load();

    if (m_editorMode)
    {
        // Find the file index matching the requested cave file
        bool found = false;
        for (int i = 0; i < (int)m_caveFilenames.size(); ++i)
        {
            if (m_caveFilenames[i] == m_editorCaveFile)
            {
                m_caveFileIndex = i;
                found = true;
                break;
            }
        }
        if (!found)
            throw std::runtime_error("Failed to load cave file: " + m_editorCaveFile);

        setCaveNumber(m_editorStartCave);
        resetGame();
        m_chosenCaveNumber = m_editorStartCave;
        m_gameState        = GameState::CaveLoad;
        m_revealCaveHUD    = true;
        m_caveActive       = true;
    }
    else if (m_survivalMode)
    {
        if (!ImGui::SFML::Init(window))
            throw std::runtime_error("Failed to initialize ImGui for Digjim Survival");
        survivalImGuiInit = true;
        survivalMenu.setVisible(true);
        m_gameState = GameState::MainMenu;
        sendSignal(GameSignal::StartMusic);
    }
    else
    {
        sendSignal(GameSignal::StartMusic);
    }

    map.load();


    

    {
        sf::Image largeIcon;
        if (largeIcon.loadFromFile("./assets/icons/DiggingJim/large_png.png"))
            window.setIcon(largeIcon);
#ifdef _WIN32
        {
            HWND hwnd = window.getNativeHandle();
            sf::Image smallIcon;
            if (smallIcon.loadFromFile("./assets/icons/DiggingJim/small_png.png"))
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
        }
#endif
    }

    sf::Vector2f cameraTarget = { 0.f, 0.f };

    bool caveActive = false;
    bool revealCaveHUD = false;

    int lastPlacedX = -1, lastPlacedY = -1;

    bool showProps = false;
    bool showtrigger = false;

    sf::Clock deltaClock;
    sf::Clock loopClock;
    float logicAccum = 0.f;
    constexpr float kLogicDt = 1.f / 64.f; // classic Digjim logic rate
    constexpr int kMaxLogicSteps = 8;

    sf::Vector2f cameraOffset = { 0, 0 };

    Camera camera({ SCREEN_WIDTH, SCREEN_HEIGHT }, { 0.f, 0.f }, { 640.f, 480.f });

    // Fixed-size virtual RT; two-pass stretch-to-fill present (no bars).
    sf::RenderTexture rt(sf::Vector2u(SCREEN_WIDTH, SCREEN_HEIGHT));
    rt.setSmooth(false);
    camera.setScrollQuantum({ 1u, 1u });
    std::unique_ptr<sf::RenderTexture> presentMidRt;

    // Present into true desktop size; window may be +1px tall for capture-friendly borderless.
    const sf::Vector2u presentTarget = m_editorFullscreen
        ? sf::VideoMode::getDesktopMode().size
        : sf::Vector2u{};

    // Fragment-only (SFML default vertex). Vert+frag legacy builtins can "succeed"
    // while leaving broken texcoords — which silently falls back to looking like nearest.
    sf::Shader presentShader;
    sf::Shader* presentShaderPtr = nullptr;
    {
        const bool ok = presentShader.loadFromFile("./assets/shaders/present.frag",
            sf::Shader::Type::Fragment);
        if (ok)
            presentShaderPtr = &presentShader;
        if (FILE* f = std::fopen("present_debug.txt", "w")) {
            const sf::Vector2u desk = sf::VideoMode::getDesktopMode().size;
            const sf::Vector2u winSz = window.getSize();
            std::fprintf(f, "present_shader=%s\n", ok ? "ok" : "FAIL");
            std::fprintf(f, "desktop=%ux%u window=%ux%u presentTarget=%ux%u\n",
                desk.x, desk.y, winSz.x, winSz.y,
                presentTarget.x, presentTarget.y);
            std::fclose(f);
        }
    }

    sf::Shader caveFilterShader;
    bool caveFilterOk = caveFilterShader.loadFromFile(
        "./assets/shaders/cave_filter.frag", sf::Shader::Type::Fragment);
    if (caveFilterOk) {
        caveFilterShader.setUniform("mode", 0.f);
        caveFilterShader.setUniform("intensity", 1.f);
        caveFilterShader.setUniform("time", 0.f);
        caveFilterShader.setUniform("textureSize",
            sf::Glsl::Vec2(static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT)));
        caveFilterShader.setUniform("viewCenter", sf::Glsl::Vec2{ 0.f, 0.f });
        caveFilterShader.setUniform("viewSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
        caveFilterShader.setUniform("pixelBlock", 1.f);
    }

    // Cave post FX ping-pong RT (parasite color blend / water wave).
    sf::RenderTexture parasiteColorRt(sf::Vector2u(SCREEN_WIDTH, SCREEN_HEIGHT));
    parasiteColorRt.setSmooth(false);
    sf::RenderTexture waterMaskRt(sf::Vector2u(SCREEN_WIDTH, SCREEN_HEIGHT));
    waterMaskRt.setSmooth(false);

    sf::Shader colorBlendShader;
    bool colorBlendOk = colorBlendShader.loadFromFile(
        "./assets/shaders/color_blend.frag", sf::Shader::Type::Fragment);
    if (colorBlendOk) {
        colorBlendShader.setUniform("blendColor", sf::Glsl::Vec3(
            97.f / 255.f, 59.f / 255.f, 106.f / 255.f)); // #613b6a
        colorBlendShader.setUniform("tint", sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f });
        colorBlendShader.setUniform("time", 0.f);
    }

    sf::Shader waterWaveShader;
    bool waterWaveOk = waterWaveShader.loadFromFile(
        "./assets/shaders/water_wave.frag", sf::Shader::Type::Fragment);
    if (waterWaveOk) {
        waterWaveShader.setUniform("time", 0.f);
        // Soft water-blue for the Color brightness layer (#4a7fa0).
        waterWaveShader.setUniform("blendColor", sf::Glsl::Vec3(
            74.f / 255.f, 127.f / 255.f, 160.f / 255.f));
        waterWaveShader.setUniform("tint", sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f });
        waterWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ 0.f, 0.f });
        waterWaveShader.setUniform("viewSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
        waterWaveShader.setUniform("rtSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
    }

    sf::RenderTexture nebulaMaskRt(sf::Vector2u(SCREEN_WIDTH, SCREEN_HEIGHT));
    nebulaMaskRt.setSmooth(false);
    sf::Shader nebulaWaveShader;
    bool nebulaWaveOk = nebulaWaveShader.loadFromFile(
        "./assets/shaders/nebula_wave.frag", sf::Shader::Type::Fragment);
    if (nebulaWaveOk) {
        nebulaWaveShader.setUniform("time", 0.f);
        nebulaWaveShader.setUniform("tint", sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f });
        nebulaWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ 0.f, 0.f });
        nebulaWaveShader.setUniform("viewSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
        nebulaWaveShader.setUniform("rtSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
    }

    sf::RenderTexture elixirMaskRt(sf::Vector2u(SCREEN_WIDTH, SCREEN_HEIGHT));
    elixirMaskRt.setSmooth(false);
    sf::Shader elixirWaveShader;
    bool elixirWaveOk = elixirWaveShader.loadFromFile(
        "./assets/shaders/elixir_wave.frag", sf::Shader::Type::Fragment);
    if (elixirWaveOk) {
        elixirWaveShader.setUniform("time", 0.f);
        elixirWaveShader.setUniform("tint", sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f });
        elixirWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ 0.f, 0.f });
        elixirWaveShader.setUniform("viewSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
        elixirWaveShader.setUniform("rtSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
    }

    sf::Shader agentWaveShader;
    bool agentWaveOk = agentWaveShader.loadFromFile(
        "./assets/shaders/agent_wave.frag", sf::Shader::Type::Fragment);
    if (agentWaveOk) {
        agentWaveShader.setUniform("time", 0.f);
        agentWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ 0.f, 0.f });
        agentWaveShader.setUniform("viewSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
        agentWaveShader.setUniform("rtSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
        agentWaveShader.setUniform("centerCount", 0);
        for (int i = 0; i < Cave::Entity::Agent::WAVE_CENTER_CAP; ++i) {
            agentWaveShader.setUniform(
                ("center" + std::to_string(i)).c_str(),
                sf::Glsl::Vec2{ 0.f, 0.f });
        }
    }

    auto bindAgentWaveCenters = [&](sf::Shader& shader, const Cave::Map& m, int offset) {
        const auto& centers = m.agentWaveCenters();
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
        sentinelWaveShader.setUniform("viewSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
        sentinelWaveShader.setUniform("rtSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
        sentinelWaveShader.setUniform("centerCount", 0);
        for (int i = 0; i < Cave::Entity::Sentinel::WAVE_CENTER_CAP; ++i) {
            sentinelWaveShader.setUniform(
                ("center" + std::to_string(i)).c_str(), sf::Glsl::Vec2{ 0.f, 0.f });
            sentinelWaveShader.setUniform(
                ("age" + std::to_string(i)).c_str(), 0.f);
        }
    }

    auto bindSentinelWaves = [&](sf::Shader& shader, const Cave::Map& m, int offset) {
        const auto& waves = m.sentinelWaveFx();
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
        zohalBoulderWaveShader.setUniform("viewSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
        zohalBoulderWaveShader.setUniform("rtSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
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
        puppeteerWaveShader.setUniform("viewSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
        puppeteerWaveShader.setUniform("rtSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
        puppeteerWaveShader.setUniform("centerCount", 0);
        for (int i = 0; i < Cave::Entity::Puppeteer::WAVE_CENTER_CAP; ++i) {
            puppeteerWaveShader.setUniform(
                ("center" + std::to_string(i)).c_str(),
                sf::Glsl::Vec2{ 0.f, 0.f });
        }
    }

    auto bindPuppeteerWaveCenters = [&](sf::Shader& shader, const Cave::Map& m, int offset) {
        const auto& centers = m.puppeteerWaveCenters();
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
        quasarBeamWaveShader.setUniform("viewSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
        quasarBeamWaveShader.setUniform("rtSize", sf::Glsl::Vec2{
            static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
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

    auto bindQuasarBeamWaves = [&](sf::Shader& shader, const Cave::Map& m, int offset) {
        const auto& waves = m.quasarBeamWaves();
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

    // View that maps the virtual screen (640x480) to fill the entire window.
    auto makeWindowView = [&]() -> sf::View {
        return sf::View(sf::FloatRect(sf::Vector2f(0.f, 0.f),
                                      sf::Vector2f((float)SCREEN_WIDTH, (float)SCREEN_HEIGHT)));
    };

    // set settings initially
    inputSystem.setJoystick(m_settings.joystickControl);
    soundManager.setVolume(m_settings.audioVolume);

    window.setView(makeWindowView());

    bool windowShown = false;

    while (window.isOpen())
    {
        const bool survivalMenuOpen = m_survivalMode && survivalMenu.visible();
        inputSystem.setIgnoreWasd(
            m_gameState == GameState::MainMenu || m_gameIsPaused || m_quitConfirmOpen
            || inventoryMenu.isOpen() || survivalMenuOpen);

        if (showtrigger && !m_survivalMode) {
            showtrigger = false;
            showProps = !showProps;
            if (showProps) {
                if (!ImGui::SFML::Init(window)) showtrigger = true;;
            }
            else ImGui::SFML::Shutdown();
        }

        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::FocusLost>()) {
                inputSystem.suppressSelfDestructUntilTabReleased();
#ifdef _WIN32
                if (g_appActive)
                    (void)window.setActive(true);
#endif
            }
            if (event->is<sf::Event::FocusGained>()) {
                inputSystem.suppressSelfDestructUntilTabReleased();
                (void)window.setActive(true);
#ifdef _WIN32
                g_appActive = true;
                LockSetForegroundWindow(LSFW_LOCK);
#endif
            }

            if (showProps || survivalImGuiInit) {
                if (!event) continue;
                ImGui::SFML::ProcessEvent(window, *event);
            }
            if (!showProps && !survivalMenuOpen) {
                inputSystem.handleEvent(event.value());
                if (const auto* text = event->getIf<sf::Event::TextEntered>())
                    handleTextInput(text->unicode);
            }

            if (event->is<sf::Event::Closed>())
            {
                if (m_survivalMode && survivalWorld && caveActive)
                    survivalWorld->save(map, this);
                window.close();
            }

            if (event->is<sf::Event::Resized>())
            {
                window.setView(makeWindowView());
            }
        }

#ifdef _WIN32
        const bool acceptInput = shouldAcceptGameplayInput(static_cast<HWND>(window.getNativeHandle()));
#else
        const bool acceptInput = shouldAcceptGameplayInput(window);
#endif

        if (acceptInput) {
            (void)window.setActive(true);
        }

        if (m_closeWindow) {
            if (m_survivalMode && survivalWorld && caveActive)
                survivalWorld->save(map, this);
#ifdef _WIN32
            if (m_editorMode) {
                // Let the parent editor reclaim focus immediately on quit.
                LockSetForegroundWindow(LSFW_UNLOCK);
                AllowSetForegroundWindow(ASFW_ANY);
            }
#endif
            window.close();
            if (m_editorMode)
                break;
        }

        window.setMouseCursorVisible(showProps || survivalMenuOpen || !acceptInput);

        if (showProps || survivalImGuiInit)
            ImGui::SFML::Update(window, deltaClock.restart());

        if (showProps) Cave::editCaveProperties(window, m_caveProperties, getCaveProperties(), map.getDiamondCount(), showtrigger);

        if (m_survivalMode && survivalMenu.visible()) {
            const Survival::MenuAction action = survivalMenu.update();
            if (action == Survival::MenuAction::Exit) {
                sendSignal(GameSignal::ExitGame);
            }
            else if (action == Survival::MenuAction::Play) {
                sendSignal(GameSignal::StopMusic);
                survivalWorld = std::make_unique<Survival::World>(Survival::World::makeNewSlotPath());
                survivalWorld->startNew(map, this);
                camera.setBounds(map.getCameraBounds());
                camera.setCentre(map.getCameraStartLocation());
                cameraOffset = { 0, 0 };
                survivalMenu.setVisible(false);
                m_caveActive = true;
                m_revealCaveHUD = true;
                m_gameState = GameState::CavePlay;
            }
            else if (action == Survival::MenuAction::Load) {
                const auto path = Survival::World::defaultSavesRoot() / survivalMenu.selectedSlot();
                auto world = std::make_unique<Survival::World>(path);
                if (world->load(map, this)) {
                    sendSignal(GameSignal::StopMusic);
                    survivalWorld = std::move(world);
                    camera.setBounds(map.getCameraBounds());
                    camera.setCentre(map.getCameraStartLocation());
                    cameraOffset = { 0, 0 };
                    survivalMenu.setVisible(false);
                    m_caveActive = true;
                    m_revealCaveHUD = true;
                    m_gameState = GameState::CavePlay;
                }
            }
        }

        if (m_survivalMode && markedAsExitedFromCave()) {
            survivalMenu.refreshSlots();
            survivalMenu.setVisible(true);
            m_gameState = GameState::MainMenu;
            sendSignal(GameSignal::StartMusic);
        }

        // ---- Fixed 64 Hz logic / uncapped (vsync) render ----
        float frameSec = loopClock.restart().asSeconds();
        if (frameSec > 0.1f) frameSec = 0.1f;
        logicAccum += frameSec;

        int logicSteps = 0;
        while (logicAccum >= kLogicDt && logicSteps < kMaxLogicSteps) {
            logicAccum -= kLogicDt;
            ++logicSteps;

            if (!showProps) {
                inputSystem.syncKeyboard(acceptInput);
                if (acceptInput)
                    inputSystem.handleJoystick();
            }

            pollNetwork();

            if (inputSystem.wasPressed(Input::Action::ActivateCheatMode)) {
                soundManager.play(Sound::Effect::Yippee);
                m_cheatMode = true;
            }

            if (cheatMode()) {
                if (inputSystem.wasPressed(Input::Action::RestartCave) && !isGameCompleted() && !isGameOver()) {
                    // Full cave restart — not an emerald death retry.
                    map.clearEmeraldCheckpoint();
                    map.markForReset();
                }
                if (inputSystem.wasPressed(Input::Action::ForwardCave) && !isGameCompleted() && !isGameOver()) {
                    map.clearEmeraldCheckpoint();
                    nextCave();
                    map.markForReset();
                }
                if (inputSystem.wasPressed(Input::Action::BackwardCave) && !isGameCompleted() && !isGameOver()) {
                    map.clearEmeraldCheckpoint();
                    decrementCaveNumber(1);
                    map.markForReset();
                }

                if (caveActive && inputSystem.wasPressed(Input::Action::ToggleFreeCamera)) {
                    m_freeCamera = !m_freeCamera;
                    if (!m_freeCamera) {
                        cameraOffset = { 0, 0 };
                        map.snapCameraToJim();
                    }
                }

                if (m_freeCamera) {
                    if (inputSystem.isPressed(Input::Action::MoveUp))
                        cameraOffset.y -= 4;
                    if (inputSystem.isPressed(Input::Action::MoveDown))
                        cameraOffset.y += 4;
                    if (inputSystem.isPressed(Input::Action::MoveLeft))
                        cameraOffset.x -= 4;
                    if (inputSystem.isPressed(Input::Action::MoveRight))
                        cameraOffset.x += 4;
                }
            }
            else {
                m_freeCamera = false;
                cameraOffset = { 0, 0 };
            }

            if (cheatMode() && developerMode()) {
                if (inputSystem.wasPressed(Input::Action::ToggleEditorProperties)) {
                    showtrigger = true;
                }
            }

            if (!m_survivalMode)
                setCaveCount(static_cast<int>(caveManager.numCaves(getCaveFileIndex())));

            if (caveActive) {
                map.update(camera);
                if (map.requiresReset()
                    && m_caveActive
                    && !onMainMenu()
                    && !isGameOver()
                    && !isGameCompleted()) {
                    if (m_survivalMode && survivalWorld) {
                        survivalWorld->respawn(map, this);
                    }
                    else if (map.hasEmeraldCheckpoint() && map.applyEmeraldCheckpointReload()) {
                        // Life already spent on CaveLoad; restore progress under uncover anim.
                    }
                    else {
                        caveManager.startCave(getCaveFileIndex(), getCaveNumber(), &m_caveProperties, &map);
                        map.prepareForPlay();
                    }
                    camera.setBounds(map.getCameraBounds());
                    if (map.resetCameraPosition()) camera.setCentre(map.getCameraStartLocation());
                    cameraOffset = { 0, 0 };
                }
                if (m_survivalMode && survivalWorld
                    && m_gameState == GameState::CavePlay
                    && !m_gameIsPaused
                    && !m_quitConfirmOpen) {
                    const sf::Vector2f streamShift = survivalWorld->updateStreaming(map, this);
                    // In-place shift keeps map size; only translate the camera (no setBounds reclamp).
                    if (streamShift.x != 0.f || streamShift.y != 0.f)
                        camera.setCentre(camera.getCenter() + streamShift);
                }
                cameraTarget = map.updateCameraLocation(camera, cameraOffset);
                if (m_freeCamera) {
                    cameraOffset.x += camera.getCenter().x - cameraTarget.x;
                    cameraOffset.y += camera.getCenter().y - cameraTarget.y;
                }
                map.updateVisibleTiles(camera);
            }

            update();

            shaderManager.update();
            levelPanel.update(camera);
            inventoryMenu.update(camera, map, caveActive);
            pauseMenu.update(camera);
            if (!m_survivalMode)
                mainMenu.update();

            const bool waiting = isMultiplayer() && m_net.waitingForTick();
            if (m_gameState != GameState::CavePlay || m_gameIsPaused || m_quitConfirmOpen)
                inputSystem.consumeGameplayLatch();
            else if (Utils::TickCounter::onTick() && !waiting)
                inputSystem.consumeGameplayLatch();

            inputSystem.update();

            if (m_revealCaveHUD && !revealCaveHUD) {
                if (!m_survivalMode) {
                    caveManager.startCave(getCaveFileIndex(), getCaveNumber(), &m_caveProperties, &map);
                    map.prepareForPlay();
                    camera.setBounds(map.getCameraBounds());
                }
                revealCaveHUD = true;
                if (m_editorMode) levelPanel.revealInstant();
                else              levelPanel.reveal();
            }

            if (!m_revealCaveHUD && revealCaveHUD) {
                revealCaveHUD = false;
                m_makeHUDDisappear ?
                    levelPanel.disappear() :
                    levelPanel.hide();
                m_makeHUDDisappear = false;
            }

            if ((m_caveActive && !caveActive)) {
                camera.setCentre(map.getCameraStartLocation());
                caveActive = true;
                map.updateVisibleTiles(camera);
            }

            if ((!m_caveActive && caveActive)) {
                if (m_survivalMode && survivalWorld)
                    survivalWorld->save(map, this);
                map.abortToMenu();
                camera.setCentre({ 0, 0 });
                caveActive = false;
                m_freeCamera = false;
                cameraOffset = { 0, 0 };
            }

            if (!(isMultiplayer() && m_net.waitingForTick()))
                Utils::incrementGlobalCounter();
        }
        if (logicSteps >= kMaxLogicSteps)
            logicAccum = 0.f;

        // ---- Render latest logic state (may run more often than 64 Hz) ----
        const bool parasiteView = caveActive && map.isLocalJimParasiteInfested();
        rt.setView(camera.view());
        rt.clear(sf::Color::Black);

        if (caveActive) {
            rt.draw(map, shaderManager.currentShader());

            const sf::View screenView(sf::FloatRect(
                { 0.f, 0.f },
                { static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) }));
            const float fxTime = static_cast<float>(globalCounter) * 0.14f;
            const bool wantLiquidWave = waterWaveOk && map.hasLiquidWaveFx();
            const bool wantNebulaWave = nebulaWaveOk && map.hasNebulaWaveFx();
            const bool wantElixirWave = elixirWaveOk && map.hasElixirWaveFx();
            const bool wantAgentWave = agentWaveOk && map.hasAgentWaveFx();
            const bool wantSentinelWave = sentinelWaveOk && map.hasSentinelWaveFx();
            const bool wantCenterTileWave = zohalBoulderWaveOk
                && (map.hasZohalBoulderWaveFx() || map.hasSoulSuckWaveFx());
            const bool wantPuppeteerWave = puppeteerWaveOk && map.hasPuppeteerWaveFx();
            const bool wantQuasarBeamWave = quasarBeamWaveOk && map.hasQuasarBeamWaveFx();

            // Nebula continuous yellow/magenta/cyan interference over diggable nebula tiles.
            if (wantNebulaWave) {
                nebulaMaskRt.setView(camera.view());
                nebulaMaskRt.clear(sf::Color::Black);
                map.drawNebulaMask(nebulaMaskRt);
                nebulaMaskRt.display();

                {
                    const sf::Vector2f c = camera.getCenter();
                    const sf::Vector2f s = camera.getSize();
                    nebulaWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
                    nebulaWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
                }
                {
                    const bool fixed = getGameOptions().fixedColours;
                    nebulaWaveShader.setUniform("tint", fixed
                        ? sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f }
                        : sf::Glsl::Vec3{
                            static_cast<float>(std::clamp(getHue(), 0, 200)) / 200.f,
                            static_cast<float>(std::clamp(getSat(), 0, 200)) / 200.f,
                            static_cast<float>(std::clamp(getLum(), 0, 200)) / 200.f,
                        });
                }
                nebulaWaveShader.setUniform("time", fxTime);
                nebulaWaveShader.setUniform("nebulaMask", nebulaMaskRt.getTexture());

                rt.display();
                parasiteColorRt.setView(screenView);
                parasiteColorRt.clear(sf::Color::Black);
                parasiteColorRt.draw(sf::Sprite(rt.getTexture()), &nebulaWaveShader);
                parasiteColorRt.display();

                rt.setView(screenView);
                rt.clear(sf::Color::Black);
                rt.draw(sf::Sprite(parasiteColorRt.getTexture()));
            }

            // Elixir continuous pink/yellow/cyan/green saturated interference.
            // Runs before water so waterlogged Souls keep water tint/effects on top.
            if (wantElixirWave) {
                elixirMaskRt.setView(camera.view());
                elixirMaskRt.clear(sf::Color::Black);
                map.drawElixirMask(elixirMaskRt);
                elixirMaskRt.display();

                {
                    const sf::Vector2f c = camera.getCenter();
                    const sf::Vector2f s = camera.getSize();
                    elixirWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
                    elixirWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
                }
                {
                    const bool fixed = getGameOptions().fixedColours;
                    elixirWaveShader.setUniform("tint", fixed
                        ? sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f }
                        : sf::Glsl::Vec3{
                            static_cast<float>(std::clamp(getHue(), 0, 200)) / 200.f,
                            static_cast<float>(std::clamp(getSat(), 0, 200)) / 200.f,
                            static_cast<float>(std::clamp(getLum(), 0, 200)) / 200.f,
                        });
                }
                elixirWaveShader.setUniform("time", fxTime);
                elixirWaveShader.setUniform("elixirMask", elixirMaskRt.getTexture());

                rt.display();
                parasiteColorRt.setView(screenView);
                parasiteColorRt.clear(sf::Color::Black);
                parasiteColorRt.draw(sf::Sprite(rt.getTexture()), &elixirWaveShader);
                parasiteColorRt.display();

                rt.setView(screenView);
                rt.clear(sf::Color::Black);
                rt.draw(sf::Sprite(parasiteColorRt.getTexture()));
            }

            // Water caustic/distort + lava distort-only wave (above elixir filter).
            if (wantLiquidWave) {
                waterMaskRt.setView(camera.view());
                waterMaskRt.clear(sf::Color::Black);
                map.drawWaterMask(waterMaskRt);
                map.drawLavaMask(waterMaskRt);
                waterMaskRt.display();

                {
                    // Use Camera getters (same centre the view was set from when drawing).
                    const sf::Vector2f c = camera.getCenter();
                    const sf::Vector2f s = camera.getSize();
                    waterWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
                    waterWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
                }
                {
                    const bool fixed = getGameOptions().fixedColours;
                    waterWaveShader.setUniform("tint", fixed
                        ? sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f }
                        : sf::Glsl::Vec3{
                            static_cast<float>(std::clamp(getHue(), 0, 200)) / 200.f,
                            static_cast<float>(std::clamp(getSat(), 0, 200)) / 200.f,
                            static_cast<float>(std::clamp(getLum(), 0, 200)) / 200.f,
                        });
                }
                waterWaveShader.setUniform("time", fxTime);
                waterWaveShader.setUniform("waterMask", waterMaskRt.getTexture());

                rt.display();
                parasiteColorRt.setView(screenView);
                parasiteColorRt.clear(sf::Color::Black);
                parasiteColorRt.draw(sf::Sprite(rt.getTexture()), &waterWaveShader);
                parasiteColorRt.display();

                rt.setView(screenView);
                rt.clear(sf::Color::Black);
                rt.draw(sf::Sprite(parasiteColorRt.getTexture()));
            }

            // Aggro Agent expanding square distort — batch centres (shader holds 8/pass).
            if (wantAgentWave) {
                {
                    const sf::Vector2f c = camera.getCenter();
                    const sf::Vector2f s = camera.getSize();
                    agentWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
                    agentWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
                }
                agentWaveShader.setUniform("time", fxTime);

                const int centerTotal = static_cast<int>(map.agentWaveCenters().size());
                bool resultInRt = true;
                for (int offset = 0; offset < centerTotal;
                    offset += Cave::Entity::Agent::WAVE_CENTER_CAP) {
                    bindAgentWaveCenters(agentWaveShader, map, offset);
                    if (resultInRt) {
                        rt.display();
                        parasiteColorRt.setView(screenView);
                        parasiteColorRt.clear(sf::Color::Black);
                        parasiteColorRt.draw(sf::Sprite(rt.getTexture()), &agentWaveShader);
                        parasiteColorRt.display();
                        resultInRt = false;
                    }
                    else {
                        rt.setView(screenView);
                        rt.clear(sf::Color::Black);
                        rt.draw(sf::Sprite(parasiteColorRt.getTexture()), &agentWaveShader);
                        rt.display();
                        resultInRt = true;
                    }
                }
                if (!resultInRt) {
                    rt.setView(screenView);
                    rt.clear(sf::Color::Black);
                    rt.draw(sf::Sprite(parasiteColorRt.getTexture()));
                }
            }

            // Sentinel protect: single expanding square with yellow tint.
            if (wantSentinelWave) {
                {
                    const sf::Vector2f c = camera.getCenter();
                    const sf::Vector2f s = camera.getSize();
                    sentinelWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
                    sentinelWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
                }

                const int waveTotal = static_cast<int>(map.sentinelWaveFx().size());
                bool resultInRt = true;
                for (int offset = 0; offset < waveTotal;
                    offset += Cave::Entity::Sentinel::WAVE_CENTER_CAP) {
                    bindSentinelWaves(sentinelWaveShader, map, offset);
                    if (resultInRt) {
                        rt.display();
                        parasiteColorRt.setView(screenView);
                        parasiteColorRt.clear(sf::Color::Black);
                        parasiteColorRt.draw(sf::Sprite(rt.getTexture()), &sentinelWaveShader);
                        parasiteColorRt.display();
                        resultInRt = false;
                    }
                    else {
                        rt.setView(screenView);
                        rt.clear(sf::Color::Black);
                        rt.draw(sf::Sprite(parasiteColorRt.getTexture()), &sentinelWaveShader);
                        rt.display();
                        resultInRt = true;
                    }
                }
                if (!resultInRt) {
                    rt.setView(screenView);
                    rt.clear(sf::Color::Black);
                    rt.draw(sf::Sprite(parasiteColorRt.getTexture()));
                }
            }

            // Zohal boulder + Funnel soul-absorb: circular center-tile distort.
            if (wantCenterTileWave) {
                {
                    const sf::Vector2f c = camera.getCenter();
                    const sf::Vector2f s = camera.getSize();
                    zohalBoulderWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
                    zohalBoulderWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
                }

                std::vector<Cave::Map::ZohalBoulderWaveFx> centerWaves = map.zohalBoulderWaveFx();
                const auto& soulWaves = map.soulSuckWaveFx();
                centerWaves.insert(centerWaves.end(), soulWaves.begin(), soulWaves.end());

                const int waveTotal = static_cast<int>(centerWaves.size());
                bool resultInRt = true;
                for (int offset = 0; offset < waveTotal;
                    offset += Cave::Entity::Boulder::WAVE_CENTER_CAP) {
                    bindCenterTileWaves(zohalBoulderWaveShader, centerWaves, offset);
                    if (resultInRt) {
                        rt.display();
                        parasiteColorRt.setView(screenView);
                        parasiteColorRt.clear(sf::Color::Black);
                        parasiteColorRt.draw(sf::Sprite(rt.getTexture()), &zohalBoulderWaveShader);
                        parasiteColorRt.display();
                        resultInRt = false;
                    }
                    else {
                        rt.setView(screenView);
                        rt.clear(sf::Color::Black);
                        rt.draw(sf::Sprite(parasiteColorRt.getTexture()), &zohalBoulderWaveShader);
                        rt.display();
                        resultInRt = true;
                    }
                }
                if (!resultInRt) {
                    rt.setView(screenView);
                    rt.clear(sf::Color::Black);
                    rt.draw(sf::Sprite(parasiteColorRt.getTexture()));
                }
            }

            // Puppeteer possess: per-tile rings expanding from each centre.
            if (wantPuppeteerWave) {
                {
                    const sf::Vector2f c = camera.getCenter();
                    const sf::Vector2f s = camera.getSize();
                    puppeteerWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
                    puppeteerWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
                }
                puppeteerWaveShader.setUniform("time", fxTime);

                const int centerTotal = static_cast<int>(map.puppeteerWaveCenters().size());
                bool resultInRt = true;
                for (int offset = 0; offset < centerTotal;
                    offset += Cave::Entity::Puppeteer::WAVE_CENTER_CAP) {
                    bindPuppeteerWaveCenters(puppeteerWaveShader, map, offset);
                    if (resultInRt) {
                        rt.display();
                        parasiteColorRt.setView(screenView);
                        parasiteColorRt.clear(sf::Color::Black);
                        parasiteColorRt.draw(sf::Sprite(rt.getTexture()), &puppeteerWaveShader);
                        parasiteColorRt.display();
                        resultInRt = false;
                    }
                    else {
                        rt.setView(screenView);
                        rt.clear(sf::Color::Black);
                        rt.draw(sf::Sprite(parasiteColorRt.getTexture()), &puppeteerWaveShader);
                        rt.display();
                        resultInRt = true;
                    }
                }
                if (!resultInRt) {
                    rt.setView(screenView);
                    rt.clear(sf::Color::Black);
                    rt.draw(sf::Sprite(parasiteColorRt.getTexture()));
                }
            }

            // Quasar beam: directional crests traveling origin → tip.
            if (wantQuasarBeamWave) {
                {
                    const sf::Vector2f c = camera.getCenter();
                    const sf::Vector2f s = camera.getSize();
                    quasarBeamWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
                    quasarBeamWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
                }
                quasarBeamWaveShader.setUniform("time", fxTime);

                const int beamTotal = static_cast<int>(map.quasarBeamWaves().size());
                bool resultInRt = true;
                for (int offset = 0; offset < beamTotal;
                    offset += Cave::Entity::Quasar::WAVE_BEAM_CAP) {
                    bindQuasarBeamWaves(quasarBeamWaveShader, map, offset);
                    if (resultInRt) {
                        rt.display();
                        parasiteColorRt.setView(screenView);
                        parasiteColorRt.clear(sf::Color::Black);
                        parasiteColorRt.draw(sf::Sprite(rt.getTexture()), &quasarBeamWaveShader);
                        parasiteColorRt.display();
                        resultInRt = false;
                    }
                    else {
                        rt.setView(screenView);
                        rt.clear(sf::Color::Black);
                        rt.draw(sf::Sprite(parasiteColorRt.getTexture()), &quasarBeamWaveShader);
                        rt.display();
                        resultInRt = true;
                    }
                }
                if (!resultInRt) {
                    rt.setView(screenView);
                    rt.clear(sf::Color::Black);
                    rt.draw(sf::Sprite(parasiteColorRt.getTexture()));
                }
            }

            // Color blend + wave wobble only on the cave preview (not HUD / pause / menus).
            if (parasiteView && colorBlendOk) {
                const bool fixed = getGameOptions().fixedColours;
                colorBlendShader.setUniform("tint", fixed
                    ? sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f }
                    : sf::Glsl::Vec3{
                        static_cast<float>(std::clamp(getHue(), 0, 200)) / 200.f,
                        static_cast<float>(std::clamp(getSat(), 0, 200)) / 200.f,
                        static_cast<float>(std::clamp(getLum(), 0, 200)) / 200.f,
                    });
                colorBlendShader.setUniform("time", fxTime);

                rt.display();
                parasiteColorRt.setView(screenView);
                parasiteColorRt.clear(sf::Color::Black);
                parasiteColorRt.draw(sf::Sprite(rt.getTexture()), &colorBlendShader);
                parasiteColorRt.display();

                rt.setView(screenView);
                rt.clear(sf::Color::Black);
                rt.draw(sf::Sprite(parasiteColorRt.getTexture()));
            }

            // Surface elixir above distort waves, then elixir color-wave only.
            if (map.hasElixirSurfaceOverlays()) {
                rt.setView(camera.view());
                map.drawElixirSurfaceOverlays(rt, shaderManager.currentShader());

                if (elixirWaveOk) {
                    elixirMaskRt.setView(camera.view());
                    elixirMaskRt.clear(sf::Color::Black);
                    map.drawElixirSurfaceMask(elixirMaskRt);
                    elixirMaskRt.display();

                    {
                        const sf::Vector2f c = camera.getCenter();
                        const sf::Vector2f s = camera.getSize();
                        elixirWaveShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
                        elixirWaveShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
                    }
                    {
                        const bool fixed = getGameOptions().fixedColours;
                        elixirWaveShader.setUniform("tint", fixed
                            ? sf::Glsl::Vec3{ 0.5f, 0.5f, 0.5f }
                            : sf::Glsl::Vec3{
                                static_cast<float>(std::clamp(getHue(), 0, 200)) / 200.f,
                                static_cast<float>(std::clamp(getSat(), 0, 200)) / 200.f,
                                static_cast<float>(std::clamp(getLum(), 0, 200)) / 200.f,
                            });
                    }
                    elixirWaveShader.setUniform("time", fxTime);
                    elixirWaveShader.setUniform("elixirMask", elixirMaskRt.getTexture());

                    rt.display();
                    parasiteColorRt.setView(screenView);
                    parasiteColorRt.clear(sf::Color::Black);
                    parasiteColorRt.draw(sf::Sprite(rt.getTexture()), &elixirWaveShader);
                    parasiteColorRt.display();

                    rt.setView(screenView);
                    rt.clear(sf::Color::Black);
                    rt.draw(sf::Sprite(parasiteColorRt.getTexture()));
                }
            }

            // Spawn / death / respawn loading tiles stay sharp above cave post-FX.
            if (map.hasLoadingOverlays()) {
                rt.setView(camera.view());
                map.drawLoadingOverlays(rt);
            }

            // Cave post filter on the playfield only — before HUD / lower UI bar.
            const uint32_t filterMode = getFilterEffect();
            if (caveFilterOk
                && filterMode != static_cast<uint32_t>(Cave::FilterEffect::None)
                && filterMode <= static_cast<uint32_t>(Cave::FilterEffect::Kuwahara)) {
                rt.display();
                caveFilterShader.setUniform("mode", static_cast<float>(filterMode));
                caveFilterShader.setUniform("intensity",
                    static_cast<float>(std::clamp(getFilterIntensity(), 0u, 100u)) / 100.f);
                caveFilterShader.setUniform("time", fxTime);
                caveFilterShader.setUniform("textureSize",
                    sf::Glsl::Vec2(static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT)));
                caveFilterShader.setUniform("pixelBlock",
                    static_cast<float>(Cave::pixelationBlockSize(getFilterIntensity())));
                {
                    const sf::Vector2f c = camera.getCenter();
                    const sf::Vector2f s = camera.getSize();
                    caveFilterShader.setUniform("viewCenter", sf::Glsl::Vec2{ c.x, c.y });
                    caveFilterShader.setUniform("viewSize", sf::Glsl::Vec2{ s.x, s.y });
                }
                caveFilterShader.setUniform("texture", sf::Shader::CurrentTexture);
                parasiteColorRt.setView(screenView);
                parasiteColorRt.clear(sf::Color::Black);
                {
                    sf::RenderStates filterStates;
                    filterStates.shader = &caveFilterShader;
                    filterStates.blendMode = sf::BlendNone;
                    parasiteColorRt.draw(sf::Sprite(rt.getTexture()), filterStates);
                }
                parasiteColorRt.display();

                rt.setView(screenView);
                rt.clear(sf::Color::Black);
                rt.draw(sf::Sprite(parasiteColorRt.getTexture()));
            }
        }

        // HUD / overlays on the stable camera view (unfiltered).
        rt.setView(camera.view());

        if (m_freeCamera) {
            sf::Vector2f markerPos = camera.getCenter();
            cameraCenter.update(camera, markerPos);
            rt.draw(cameraCenter);
        }

        if (m_survivalMode && caveActive && survivalWorld) {
            const sf::Vector2i coords = survivalWorld->playerDisplayCoords(map);
            jimPositionDisplay.update(camera, "",
                { static_cast<float>(coords.x), static_cast<float>(coords.y) }, -25.f);
            // No tint.frag — solid rect + font text must not run the tile shader (AV).
            rt.draw(jimPositionDisplay);
        }

        if (developerMode() && (cameraOffset.x != 0 || cameraOffset.y != 0)) {
            cameraPositionDisplay.update(camera, "Camera", { camera.getCenter().x, camera.getCenter().y }, 16.0);
            cameraOffsetDisplay.update(camera, "Offset", { cameraOffset.x, cameraOffset.y }, 35.0);
            fpsCounter.update(camera);
            rt.draw(jimPositionDisplay);
            rt.draw(cameraPositionDisplay);
            rt.draw(cameraOffsetDisplay);
            rt.draw(fpsCounter);
            if (!m_freeCamera) {
                cameraCenter.update(camera, cameraTarget);
                rt.draw(cameraCenter);
            }
        }
        if (!caveActive && !m_survivalMode) rt.draw(mainMenu, shaderManager.defaultShader());

        // Inventory draws its own chrome without tint.frag (outline/bg/numbers).
        rt.draw(inventoryMenu, shaderManager.defaultShader());
        rt.draw(levelPanel, shaderManager.defaultShader());
        rt.setView(camera.view());
        map.drawQuestoBubbles(rt);
        rt.draw(pauseMenu, shaderManager.defaultShader());

        rt.display();

        Utils::presentPrescaled(window, rt, SCREEN_WIDTH, SCREEN_HEIGHT, presentShaderPtr,
            false, presentTarget, &presentMidRt);
        if (showProps || survivalImGuiInit) ImGui::SFML::Render(window);
        window.display();

        if (!windowShown) {
            window.setVisible(true);
#ifdef _WIN32
            if (HWND hwnd = static_cast<HWND>(window.getNativeHandle())) {
                ShowWindow(hwnd, SW_SHOW);
                if (m_editorFullscreen)
                    SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0,
                        SWP_NOSIZE | SWP_NOMOVE | SWP_SHOWWINDOW);
            }
#endif
            windowShown = true;
        }
    }

    if (survivalImGuiInit)
        ImGui::SFML::Shutdown();

#ifdef _WIN32
    LockSetForegroundWindow(LSFW_UNLOCK);
    HWND hwnd = static_cast<HWND>(window.getNativeHandle());
    if (hwnd && g_prevWndProc) {
        SetWindowLongPtr(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_prevWndProc));
        g_prevWndProc = nullptr;
    }
#endif
}

void Game::update() {
    switch (m_gameState) {
    case GameState::MainMenu:
        break;

    case GameState::CavePlay:
        if (m_caveProperties.unlimitedTime) {
            m_time = static_cast<int>(TIME_MAX) * 64 + 63;
        }
        else if (!m_gameIsPaused && m_time > 0 && !m_freezeCaveTimer && !(isMultiplayer() && m_net.waitingForTick())) {
            m_time--;
        }
        break;

    case GameState::CavePass:
        if (m_caveProperties.unlimitedTime)
            break;
        // Convert leftover time into bonus points at end of cave
        if (m_time > 0) {
            m_score++;
            m_time -= 64;
        }
        break;

    default:
        break;
    }

    // Always check for extra lives regardless of state
    checkExtraLife();

    // Update sound manager
    soundManager.update();
}

// ----------------------------------------------------------------------------------
// Useful getters/setters
// ----------------------------------------------------------------------------------

int Game::getDiamondValue() const {
    if (m_gameState == GameState::CaveLoad) return m_caveProperties.diamondValue;
    return caveQuotaReached()
        ? m_caveProperties.extraDiamondValue
        : m_caveProperties.diamondValue;
}

int Game::getCollected() const {
    return m_collected;
}

int Game::getQuota() const {
    return m_caveProperties.quota;
}

int Game::getCaveNumber() const {
    return m_caveNumber;
}

void Game::setCaveNumber(const int& num) {
    m_caveNumber = num;
}

int Game::getCaveCount() const {
    return m_caveCount;
}

std::vector<std::string> Game::getCaveFiles() {
    return m_caveFilenames;
}

void Game::setCaveCount(const int& num) {
    m_caveCount = num;
}

void Game::nextCave() {
    if (m_caveNumber == getCaveCount()) {
        sendSignal(GameSignal::GameCompleted);
    }
    else {
        incrementCaveNumber(1);
    }
}

void Game::incrementCaveNumber(const int& inc) {
    m_caveNumber = std::min(m_caveNumber + inc, getCaveCount());
}

void Game::decrementCaveNumber(const int& dec) {
    m_caveNumber = std::max(m_caveNumber - dec, 1);
}

int Game::getTime() const {
    return m_time / 64;
}

void Game::setTime(const int& seconds) {
    // Do not set time if the game is completed or over
    if (m_gameState == GameState::GameDone || m_gameState == GameState::GameOver) return;
    m_time = seconds * 64;
}

int Game::getLives() const {
    return m_lives;
}

void Game::addLives(int amount) {
    if (amount == 0) return;
    m_lives = std::max(0, m_lives + amount);
}

void Game::addTimeSeconds(int seconds) {
    if (seconds == 0) return;
    if (m_gameState == GameState::GameDone || m_gameState == GameState::GameOver) return;
    if (unlimitedCaveTime()) return;
    m_time = std::max(0, m_time + seconds * 64);
}

int Game::getTimeTicks() const {
    return m_time;
}

void Game::setTimeTicks(int ticks) {
    if (m_gameState == GameState::GameDone || m_gameState == GameState::GameOver) return;
    m_time = std::max(0, ticks);
}

void Game::setCollected(int count) {
    m_collected = std::max(0, count);
}

void Game::setScore(int score) {
    m_score = std::max(0, score);
}

int Game::getScore() const {
    return m_score;
}

int Game::getHue() const {
    return m_caveProperties.hue;
}

int Game::getSat() const {
    return m_caveProperties.sat;
}

int Game::getLum() const {
    return m_caveProperties.lum;
}

uint32_t Game::getFilterEffect() const {
    return m_caveProperties.filterEffect;
}

uint32_t Game::getFilterIntensity() const {
    return m_caveProperties.filterIntensity;
}

Cave::Properties Game::getCaveProperties() {
    return m_caveProperties;
}

void Game::setCaveProperties(const Cave::Properties& properties) {
    m_caveProperties = properties;
}

// ----------------------------------------------------------------------------------
// Useful conditionals
// ----------------------------------------------------------------------------------

bool Game::isGamePaused() const {
    return m_gameIsPaused;
}

bool Game::isQuitConfirmOpen() const {
    return m_quitConfirmOpen;
}

bool Game::isGameCompleted() const {
    return m_gameState == GameState::GameDone;
}

bool Game::isGameOver() const {
    return m_gameState == GameState::GameOver;
}

bool Game::onMainMenu() const {
    return m_gameState == GameState::MainMenu;
}

bool Game::onCavePass() const {
    return m_gameState == GameState::CavePass;
}

int Game::getCaveFileIndex() {
    return m_caveFileIndex;
}

void Game::setCaveFileIndex(int caveFileIndex) {
    m_caveFileIndex = caveFileIndex;
}

bool Game::markedAsExitedFromCave() {
    if (!m_exitedFromCave) return false;
    m_exitedFromCave = false;
    return true;
}

bool Game::developerMode() const {
    return m_developerMode;
}

bool Game::cheatMode() const {
    return m_cheatMode || m_developerMode;
}

bool Game::isFreeCamera() const {
    return m_freeCamera && cheatMode();
}

bool Game::caveQuotaReached() const {
    return m_collected >= m_caveProperties.quota;
}

bool Game::isTimeWarning() const {
    return (m_gameState == GameState::CavePlay && getTime() <= 10);
}

// ----------------------------------------------------------------------------------
// Other Internal Logic
// ----------------------------------------------------------------------------------

int Game::initialCaveTime() const {
    const uint32_t seconds = m_caveProperties.unlimitedTime ? TIME_MAX : m_caveProperties.time;
    return static_cast<int>(seconds) * 64 + 63;
}

void Game::resetCaveState() {
    m_gameState = GameState::CaveLoad;
    m_time = initialCaveTime();
    m_collected = 0;
    m_gameIsPaused = false;
    m_quitConfirmOpen = false;
    m_freezeCaveTimer = false;
}

void Game::resetGame() {
    m_lives = INITIAL_LIVES;
    m_score = 0;
}

void Game::checkExtraLife() {
    while (m_score >= m_extraLifeThreshold) {
        soundManager.play(Sound::Effect::Yahoo);
        m_extraLifeThreshold += EXTRA_LIFE_SCORE_STEP;
        m_lives++;
    }
}

void Game::setRefreshrate() {
    // Logic runs on a fixed 64 Hz step; render follows the display (vsync).
    window.setVerticalSyncEnabled(true);
    window.setFramerateLimit(0);
}

GameSettings Game::getGameOptions() const {
    return m_settings;
}

void Game::commitGameOptions(const GameSettings& options) {
    bool startMusic = !m_settings.audio && options.audio;
    bool stopMusic = m_settings.audio && !options.audio;
    m_settings = options;
    inputSystem.setJoystick(options.joystickControl);
    soundManager.setVolume(options.audioVolume);
    if (startMusic) sendSignal(GameSignal::StartMusic);
    if (stopMusic) sendSignal(GameSignal::StopMusic);
    saveGameOptionsToFile(m_settings, SETTINGS_FILE);
}

const Net::PlayerInput& Game::mpInput(int id) const {
    static const Net::PlayerInput empty;
    if (id < 0 || id >= Net::MaxPlayers) return empty;
    return m_mpInputs[static_cast<size_t>(id)];
}

void Game::handleTextInput(std::uint32_t unicode) {
    m_textChar = unicode;
}

std::uint32_t Game::takeTextInput() {
    const std::uint32_t ch = m_textChar;
    m_textChar = 0;
    return ch;
}

void Game::pollNetwork() {
    m_net.poll(1.f / 64.f);
    if (m_net.consumePartyEnded() && m_gameState != GameState::MainMenu)
        sendSignal(GameSignal::GotoMainMenu);

    const Net::PlayerInput local = sampleLocalInput();
    if (isMultiplayer())
        m_net.submitLocalInput(local);
    m_mpInputs[0] = local;
}

Net::PlayerInput Game::sampleLocalInput() const {
    Net::PlayerInput local;
    local.up = inputSystem.gameplayHeld(Input::Action::MoveUp);
    local.down = inputSystem.gameplayHeld(Input::Action::MoveDown);
    local.left = inputSystem.gameplayHeld(Input::Action::MoveLeft);
    local.right = inputSystem.gameplayHeld(Input::Action::MoveRight);
    local.collect = inputSystem.gameplayHeld(Input::Action::Collect);
    local.selfDestruct = inputSystem.gameplayHeld(Input::Action::SelfDestruct);
    return local;
}

bool Game::consumeSimTick() {
    if (!isMultiplayer()) {
        m_mpInputs[0] = sampleLocalInput();
        return true;
    }
    return m_net.tryBeginSimTick(m_mpInputs);
}

Game::DoorCount Game::countCaveDoors(int fileIndex, int caveNumber) const {
    if (m_doorLookup) return m_doorLookup(fileIndex, caveNumber);
    return {};
}

void Game::setCaveDoorLookup(const std::function<DoorCount(int, int)>& lookup) {
    m_doorLookup = lookup;
}