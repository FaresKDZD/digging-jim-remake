#pragma once
#include "Game/Game.h"
#include "Cave/Settings/Settings.h"
#include "Cave/Map/Map.h"
#include "Cave/Manager/File.h"
#include "Image/Manager.h"
#include <SFML/Graphics.hpp>
#include <cstdint>
#include <vector>
#include <string>

namespace HUD::Editor { class Panel; }

/// @brief The name displayed in the editor window title bar.
const std::string EDITOR_NAME = "Digging Jim Builder";

/**
 * @class Editor
 * @brief Central controller for the Digging Jim Builder cave editor.
 *
 * Editor owns the game instance and cave settings used throughout the editor session.
 * throughout the editor session. All user interactions (menu items, keyboard
 * shortcuts, toolbar buttons) are routed through public action*() methods that
 * set private boolean flags. Each flag is consumed once per frame inside run(),
 * which holds the main loop and all local rendering state. This deferred
 * pattern keeps the HUD and toolbar code free of direct state mutation.
 */
class Editor {
public:

    // ----------------------------------------------------------------------------------
    // Construction
    // ----------------------------------------------------------------------------------

    /// @brief Construct a new Editor instance with default values.
    Editor();

    /**
     * @brief Launch the editor and enter the main loop.
     *
     * Creates the window, loads assets, and runs until the user closes
     * the editor. Returns true on clean exit.
     */
    bool run();

    // ----------------------------------------------------------------------------------
    // File actions
    // ----------------------------------------------------------------------------------

    /// @brief Request a new blank cave file, discarding current contents.
    void actionNewFile();

    /// @brief Open the file-open dialog to load a cave file.
    void actionOpenFile();

    /// @brief Save the current cave file, prompting for a path if unsaved.
    void actionSaveFile();

    /// @brief Always prompt for a save path, even if the file was previously saved.
    void actionSaveFileAs();

    /// @brief Close the editor window.
    void actionExit();

    // ----------------------------------------------------------------------------------
    // Level navigation
    // ----------------------------------------------------------------------------------

    /// @brief Navigate to the next cave in the file.
    void actionNextLevel();

    /// @brief Navigate to the previous cave in the file.
    void actionPrevLevel();

    // ----------------------------------------------------------------------------------
    // Level editing
    // ----------------------------------------------------------------------------------

    /// @brief Insert a new blank cave after the current one.
    void actionInsertLevel();

    /// @brief Delete the current cave from the file.
    void actionDeleteLevel();

    /// @brief Reset the current cave to a blank state (solid wall border, dirt fill).
    void actionClearLevel();

    /// @brief Copy the current cave's tile data to the clipboard.
    void actionCopyLevel();

    /// @brief Paste clipboard tile data into the current cave.
    void actionPasteLevel();

    /// @brief Copy the current tile selection.
    void actionCopySelection();

    /// @brief Paste the tile selection at the cursor.
    void actionPasteSelection();

    /// @brief Randomly distribute the selected entity across the cave interior.
    void actionRandomDist();

    // ----------------------------------------------------------------------------------
    // Dialogs
    // ----------------------------------------------------------------------------------

    /// @brief Open the editor settings dialog.
    void actionShowSettings();

    /// @brief Open the cave properties dialog for the current cave.
    void actionShowCaveProperties();

    /// @brief Open the caves list window for the current file.
    void actionShowCavesList();


    // ----------------------------------------------------------------------------------
    // View
    // ----------------------------------------------------------------------------------

    /**
     * @brief Toggle between normal (32px) and small (16px) tile display.
     * @param small Pass true to enable small blocks, false for normal size.
     */
    void actionSetSmallBlocks(bool small);

    /// @brief Returns true if small block mode is currently active.
    bool isSmallBlocks() const { return m_smallBlocks; }

    // ----------------------------------------------------------------------------------
    // Cursor
    // ----------------------------------------------------------------------------------

    /// @brief Change the mouse cursor to the given SFML cursor type.
    /// @param type The SFML cursor shape to apply.
    void actionChangeCursor(sf::Cursor::Type type);

    // ----------------------------------------------------------------------------------
    // Test
    // ----------------------------------------------------------------------------------

    /// @brief Save the current file and launch the game to test from the current cave.
    void actionTest();

    /// @brief Toggle in-editor physics simulation. A second press restores the cave.
    void actionSimulate();

    /// @brief Open the Simulate speed dropdown (Pause / 1x / 2x / 10x).
    void actionOpenSimSpeedMenu();

    /// @brief True while in-editor Simulate is running.
    bool isSimulating() const { return m_simulating; }

    /// @brief Simulation steps per frame while simulating (0 = paused).
    int simSpeed() const { return m_simSpeed; }

    /// @brief Set simulation speed: 0 pause, 1 normal, 2 double, 10 tenfold.
    void setSimSpeed(int speed);

    // ----------------------------------------------------------------------------------
    // Undo
    // ----------------------------------------------------------------------------------

    /// @brief Request an undo of the last edit.
    void actionUndo();

    /// @brief Request a redo of the last undone edit.
    void actionRedo();

    /// @brief True when an undo snapshot is available.
    bool canUndo() const { return !m_undoStack.empty(); }

    /// @brief True when a redo snapshot is available.
    bool canRedo() const { return !m_redoStack.empty(); }

    /**
     * @brief Snapshot the current file and map state before an edit is applied.
     *
     * Must be called immediately before any destructive edit so that
     * actionUndo() can restore this state. Also sets m_isDirty and clears redo.
     *
     * @param map The current cave map.
     */
    void saveUndoSnapshot(Cave::Map& map);

    // ----------------------------------------------------------------------------------
    // Implementation helpers
    // ----------------------------------------------------------------------------------

    /// @brief Fill the current cave with a blank layout (border walls, dirt interior).
    /// @param map The cave map to clear.
    void clearLevel(Cave::Map& map);

    /// @brief Copy the current map's tiles, wells, portals, cosmics, and cave properties.
    /// @param map The cave map to copy from.
    void copyLevel(const Cave::Map& map);

    /// @brief Paste the clipboard into the current map, including cave properties.
    /// @param map The cave map to paste into.
    void pasteLevel(Cave::Map& map);

    /// @brief Copy the highlighted tile rectangle into the selection clipboard.
    void copySelection(const Cave::Map& map);

    /// @brief Paste the selection clipboard with its top-left at (destX, destY).
    void pasteSelection(Cave::Map& map, int destX, int destY);

    /// Inclusive paint range: interior only, or the full map including the border ring.
    int paintMin() const { return settings.editableBorders ? 0 : 1; }
    int paintMaxX(int width) const { return settings.editableBorders ? width - 1 : width - 2; }
    int paintMaxY(int height) const { return settings.editableBorders ? height - 1 : height - 2; }

    /**
     * @brief Write the live map state back into the loadedFile cave entry.
     *
     * Called before navigating away from a cave so that tile edits are not lost.
     *
     * @param map              The live cave map.
     * @param loadedFile       The file whose cave entry will be updated.
     * @param currentCaveIndex Index of the cave to sync.
     */
    void syncCurrentCave(Cave::Map& map, Cave::File& loadedFile, int currentCaveIndex);

    /**
     * @brief Insert a new blank cave after the current index.
     * @param map              The live cave map (used to sync before inserting).
     * @param loadedFile       The file to insert into.
     * @param currentCaveIndex Updated in-place to point to the new cave.
     */
    void insertLevel(Cave::Map& map, Cave::File& loadedFile, int& currentCaveIndex);

    /**
     * @brief Delete the cave at the current index.
     * @param map              The live cave map.
     * @param loadedFile       The file to delete from.
     * @param currentCaveIndex Updated in-place after deletion.
     */
    void deleteLevel(Cave::Map& map, Cave::File& loadedFile, int& currentCaveIndex);

    /**
     * @brief Save the file to the existing saved path, or call saveFileAs if unsaved.
     * @param map              The live cave map (synced before saving).
     * @param loadedFile       The file to save.
     * @param currentCaveIndex Index of the currently active cave.
     * @param showDoorWarnings If true, show missing-door warnings after a successful save.
     */
    void saveFile(Cave::Map& map, Cave::File& loadedFile, int currentCaveIndex, bool showDoorWarnings = true);

    /**
     * @brief Prompt the user for a save path and write the file.
     * @param map              The live cave map (synced before saving).
     * @param loadedFile       The file to save.
     * @param currentCaveIndex Index of the currently active cave.
     * @param showDoorWarnings If true, show missing-door warnings after a successful save.
     */
    void saveFileAs(Cave::Map& map, Cave::File& loadedFile, int currentCaveIndex, bool showDoorWarnings = true);

    // ----------------------------------------------------------------------------------
    // Public members
    // ----------------------------------------------------------------------------------

    /// @brief Embedded game instance used for cave rendering and property management.
    Game             game;

    /// @brief Editor-specific cave settings (animation, random dist, etc.).
    Cave::Settings   settings;

private:

    // ----------------------------------------------------------------------------------
    // Deferred action flags
    // ----------------------------------------------------------------------------------

    /// @brief Set by actionNewFile(); handled each frame in run().
    bool m_doNewFile       = false;

    /// @brief Set by actionOpenFile(); handled each frame in run().
    bool m_doOpenFile      = false;

    /// @brief Set by actionSaveFile(); handled each frame in run().
    bool m_doSaveFile      = false;

    /// @brief Set by actionSaveFileAs(); handled each frame in run().
    bool m_doSaveFileAs    = false;

    /// @brief Set by actionExit(); handled each frame in run().
    bool m_doExit          = false;

    /// @brief Set by actionNextLevel(); handled each frame in run().
    bool m_doNextLevel     = false;

    /// @brief Set by actionPrevLevel(); handled each frame in run().
    bool m_doPrevLevel     = false;

    /// @brief Set by actionInsertLevel(); handled each frame in run().
    bool m_doInsertLevel   = false;

    /// @brief Set by actionDeleteLevel(); handled each frame in run().
    bool m_doDeleteLevel   = false;

    /// @brief Set by actionClearLevel(); handled each frame in run().
    bool m_doClearLevel    = false;

    /// @brief Set by actionCopyLevel(); handled each frame in run().
    bool m_doCopyLevel     = false;

    /// @brief Set by actionPasteLevel(); handled each frame in run().
    bool m_doPasteLevel    = false;

    /// @brief Set by actionCopySelection(); handled each frame in run().
    bool m_doCopySelection = false;

    /// @brief Set by actionPasteSelection(); handled each frame in run().
    bool m_doPasteSelection = false;

    /// @brief Set by actionRandomDist(); handled each frame in run().
    bool m_doRandomDist    = false;

    /// @brief Set by actionShowSettings(); handled each frame in run().
    bool m_doShowSettings  = false;

    /// @brief Set by actionShowCaveProperties(); handled each frame in run().
    bool m_doShowCaveProps = false;

    /// @brief Open Cosmic Settings after right-clicking a placed Singularity.
    bool m_doShowCosmicSettings = false;

    /// @brief Set by actionShowCavesList(); opens the caves list window.
    bool m_showCavesList = false;

    /// @brief Skip outside-click close for a couple of frames after opening the list.
    int m_cavesListIgnoreClick = 0;

    /// @brief Whether small (16px) block mode is active.
    bool m_smallBlocks     = false;

    /// @brief Cave view zoom. 1 = normal (640x480 world), 0.5 = small blocks, >1 zoomed in.
    float m_viewZoom       = 1.f;

    /// @brief Set by actionUndo(); handled each frame in run().
    bool m_doUndo          = false;

    /// @brief Set by actionRedo(); handled each frame in run().
    bool m_doRedo          = false;

    /// @brief Set by actionTest(); handled each frame in run().
    bool m_doTest          = false;

    /// @brief Set by actionSimulate(); handled each frame in run().
    bool m_doSimulate      = false;

    /// @brief True while in-editor Simulate is running.
    bool m_simulating      = false;

    /// @brief Map updates per rendered frame while simulating (0 = paused).
    int m_simSpeed = 1;

    /// @brief Set by right-clicking Simulate while running; opens the speed popup.
    bool m_openSimSpeedMenu = false;

    // ----------------------------------------------------------------------------------
    // Undo / redo state
    // ----------------------------------------------------------------------------------

    struct EditorSnapshot {
        std::vector<Cave::Data> caves;
        int currentCaveIndex = 0;
        std::vector<Cave::Entity::Animation> previewAnims;
    };

    std::vector<EditorSnapshot> m_undoStack;
    std::vector<EditorSnapshot> m_redoStack;

    /// @brief Cave state captured when Simulate was turned on.
    EditorSnapshot m_simulateSnap;

    Cave::File* m_activeFile = nullptr;
    int* m_activeCaveIndex = nullptr;

    int m_cavesListGoTo = -1;
    int m_cavesListDup = -1;
    int m_cavesListDel = -1;
    int m_cavesListMoveFrom = -1;
    int m_cavesListMoveTo = -1;
    int m_cavesListRename = -1;
    int m_cavesListRenameCommit = -1;
    bool m_cavesListRenameFocus = false;
    char m_cavesListRenameBuf[65] = {};
    std::string m_cavesListRenameCommitName;

    void clearUndoHistory();
    void applyEditorSnapshot(const EditorSnapshot& snap, Cave::Map& map, Cave::File& loadedFile, int& currentCaveIndex);
    void startSimulate(Cave::Map& map);
    /// @param allowCancel When true, dialog includes Cancel which leaves Simulate running.
    void stopSimulate(Cave::Map& map, Cave::File& loadedFile, int& currentCaveIndex, bool allowCancel = true);
    void drawCavesListWindow(int currentCaveIndex, Cave::File& loadedFile);
    void reorderCaves(Cave::File& loadedFile, int& currentCaveIndex, int from, int to);

    // ----------------------------------------------------------------------------------
    // File state
    // ----------------------------------------------------------------------------------

    /// @brief Full path to the last successfully saved file, empty if never saved.
    std::string m_savedFilePath;

    /// @brief True if there are unsaved edits since the last save or file load.
    bool m_isDirty = false;

    /// @brief Ignore cave/panel mouse until LMB+RMB are released after a native dialog.
    /// Stops open/save double-clicks from painting into the preview.
    bool m_suppressEditorMouseUntilRelease = false;

    /// @brief True when developer mode is active (toggled with Ctrl+D).
    bool m_developerMode = false;

    /// @brief Tile data copied by copyLevel(), pasted by pasteLevel().
    std::vector<char> m_clipboardTileData;
    std::vector<Cave::WellRecord> m_clipboardWells;
    std::vector<Cave::PortalRecord> m_clipboardPortals;
    std::vector<Cave::CosmicRecord> m_clipboardCosmics;
    std::vector<Cave::GenomRecord> m_clipboardGenoms;
    std::vector<Cave::HiveBubbleRecord> m_clipboardHiveBubbles;
    std::vector<Cave::HiveBubbleRecord> m_clipboardWaterUnders;
    std::vector<Cave::HiveBubbleRecord> m_clipboardElixirSurfaceUnders;
    std::vector<Cave::TrapFullRecord> m_clipboardTrapFulls;
    std::vector<Cave::PortalRecord> m_clipboardQuests;
    std::vector<Cave::PortalRecord> m_clipboardSingerBands;
    Cave::Properties m_clipboardProperties{};

    bool m_hasSelection = false;
    int  m_selX0 = 0, m_selY0 = 0, m_selX1 = 0, m_selY1 = 0;
    int  m_clipW = 0, m_clipH = 0;
    std::vector<char> m_selectionClipboard;
    std::vector<int32_t> m_selectionWellPacked;
    std::vector<int32_t> m_selectionWellCap;
    std::vector<int32_t> m_selectionPortalPacked;
    std::vector<int32_t> m_selectionGenomPacked;
    std::vector<int32_t> m_selectionTrapPacked;
    std::vector<int32_t> m_selectionTrapLook;
    std::vector<int32_t> m_selectionQuestoPacked;
    std::vector<int32_t> m_selectionSingerBand;

    // ----------------------------------------------------------------------------------
    // Internal helpers
    // ----------------------------------------------------------------------------------

    /// @brief Pointer to the editor's render window, set at the start of run().
    sf::RenderWindow* m_window = nullptr;

    /// @brief Handle keyboard shortcut events.
    /// @param e The key-pressed event to process.
    void handleShortcuts(const sf::Event::KeyPressed& e, HUD::Editor::Panel* panel);

    /// @brief After tinyfd dialogs, ignore editor mouse until buttons are released.
    void suppressEditorMouseAfterNativeDialog();

    /**
     * @brief Check all caves for missing/mismatched start/exit doors and show warnings.
     *
     * Used after save, when saving on editor exit, and before Test.
     *
     * @param loadedFile The file whose caves will be checked.
     */
    void checkSaveWarnings(const Cave::File& loadedFile);

    /**
     * @brief Prompt the user to save if there are unsaved changes.
     *
     * Shows a Yes/No/Cancel dialog. Yes triggers a save; No skips it.
     * Cancel causes the caller to abort its operation.
     *
     * @param map              The live cave map (needed if save is triggered).
     * @param loadedFile       The current file.
     * @param currentCaveIndex Index of the active cave.
     * @param window           Owner window for the dialogs.
     * @return true if the caller should proceed, false if the user cancelled.
     */
    bool checkUnsavedChanges(Cave::Map& map, Cave::File& loadedFile, int currentCaveIndex);
};
