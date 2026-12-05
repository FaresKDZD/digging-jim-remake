#pragma once
#include <map>
#include <optional>
#include <string>
#include <SFML/Graphics.hpp>
#include "Cave/Entity/Entity.h"
#include "Cave/Entity/Type.h"
#include "Cave/Settings/Settings.h"
#include "Renderer/TileRenderer.h"
#include "Utils/Counter.h"
#include "Camera/Camera.h"
#include "Cave/Map/Map.h"

class Editor;

namespace HUD::Editor {

    /**
     * @class Panel
     * @brief The right-hand side panel of the editor, containing the entity picker,
     *        minimap, coordinate display, fill mode buttons, and test button.
     *
     * Panel is an SFML Drawable that renders directly into the editor's render texture.
     * It is updated once per frame via update(), which repositions all elements relative
     * to the panel camera and rebuilds the minimap vertex array from the live cave map.
     * Mouse interaction is forwarded from the Editor's event loop via handleClick() and
     * handleRelease().
     */
    class Panel : public sf::Drawable, public sf::Transformable {
    public:

        // ----------------------------------------------------------------------------------
        // Construction
        // ----------------------------------------------------------------------------------

        /// @brief Construct the panel with a pointer to the owning Editor.
        /// @param editor Pointer to the Editor instance that owns this panel.
        Panel(::Editor* editor);

        // ----------------------------------------------------------------------------------
        // Initialisation
        // ----------------------------------------------------------------------------------

        /// @brief Load all textures and initialise sprites used by the panel.
        void load();

        // ----------------------------------------------------------------------------------
        // Entity picker
        // ----------------------------------------------------------------------------------

        /**
         * @brief Select the entity at grid position (x, y) in the entity palette.
         * @param x Column index (0–2).
         * @param y Row index (0–19).
         */
        void selectType(const int& x, const int& y);

        /// @brief Eyedropper: select the palette tool matching a placed/runtime entity type.
        void pickEntityType(Cave::Entity::Type type);

        /// Variant palette cells after the door row. Tools menu and dropdowns use these.
        static constexpr int PegulSlotX = 0, PegulSlotY = 24;
        static constexpr int FusionSlotX = 1, FusionSlotY = 27;
        static constexpr int AgentSlotX = 0, AgentSlotY = 42;
        static constexpr int AngelSlotX = 1, AngelSlotY = 42;
        static constexpr int JimlinSlotX = 2, JimlinSlotY = 42;
        static constexpr int PuppeteerSlotX = 1, PuppeteerSlotY = 36;
        static constexpr int SquipusSlotX = 2, SquipusSlotY = 35;
        static constexpr int BuilditSlotX = 2, BuilditSlotY = 22;
        static constexpr int PatrolSlotX = 0, PatrolSlotY = 37;
        static constexpr int QuasarSlotX = 1, QuasarSlotY = 37;
        static constexpr int SentinelSlotX = 2, SentinelSlotY = 37;
        static constexpr int ViroSlotX = 0, ViroSlotY = 38;
        static constexpr int ShelledSlotX = 1, ShelledSlotY = 38;
        static constexpr int SnowSlotX = 0, SnowSlotY = 12;
        static constexpr int SnowBoulderSlotX = 1, SnowBoulderSlotY = 14;
        static constexpr int YetiSlotX = 2, YetiSlotY = 38;
        static constexpr int SleeperSlotX = 0, SleeperSlotY = 39;
        static constexpr int SnowStormSlotX = 1, SnowStormSlotY = 39;
        static constexpr int NebulaSlotX = 1, NebulaSlotY = 12;
        static constexpr int ElixirSlotX = 0, ElixirSlotY = 13;
        static constexpr int SoulSlotX = 2, SoulSlotY = 39;
        static constexpr int FunnelSlotX = 0, FunnelSlotY = 41;
        static constexpr int MesmerSlotX = 2, MesmerSlotY = 41;
        static constexpr int ParagonSlotX = 0, ParagonSlotY = 15;
        static constexpr int ZohalSlotX = 2, ZohalSlotY = 40;
        static constexpr int SandSlotX = 0, SandSlotY = 10;
        static constexpr int ShaleSlotX = 1, ShaleSlotY = 10;
        static constexpr int MolderSlotX = 1, MolderSlotY = 41;
        static constexpr int RadiozoSlotX = 0, RadiozoSlotY = 40;
        static constexpr int HeavenGullSlotX = 1, HeavenGullSlotY = 40;
        static constexpr int HydranSlotX = 0, HydranSlotY = 35;
        static constexpr int BuoyaSlotX = 1, BuoyaSlotY = 35;
        static constexpr int GateSlotX = 1, GateSlotY = 19;
        static constexpr int JimlinBlockSlotX = 2, JimlinBlockSlotY = 19;
        static constexpr int JimlinShipSlotX = 0, JimlinShipSlotY = 20;
        static constexpr int SpaceSlotX = 0, SpaceSlotY = 0;
        static constexpr int DirtSlotX = 1, DirtSlotY = 0;
        static constexpr int MossSlotX = 2, MossSlotY = 11;
        static constexpr int PyrozoSlotX = 1, PyrozoSlotY = 28;
        static constexpr int GenomSlotX = 0, GenomSlotY = 33;
        static constexpr int HiveMatriarchSlotX = 2, HiveMatriarchSlotY = 33;
        static constexpr int HiveWallSlotX = 1, HiveWallSlotY = 33;
        static constexpr int FishSlotX = 1, FishSlotY = 34;
        static constexpr int SingerSlotX = 2, SingerSlotY = 21;
        static constexpr int CoralSlotX = 2, CoralSlotY = 34;

        /// @brief True if this palette cell is the shared Pegul slot.
        bool isPegulSlot(const int& x, const int& y) const;

        /// @brief Current Pegul variant painted by the shared palette slot.
        Cave::Entity::Type getPegulType() const { return m_pegulType; }

        /// @brief Switch the Pegul palette slot to a variant and select it.
        void setPegulType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the shared Fusion slot.
        bool isFusionSlot(const int& x, const int& y) const;

        /// @brief Current Fusion variant painted by the shared palette slot.
        Cave::Entity::Type getFusionType() const { return m_fusionType; }

        /// @brief Switch the Fusion palette slot to a variant and select it.
        void setFusionType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the shared Pyrozo slot.
        bool isPyrozoSlot(const int& x, const int& y) const;

        /// @brief Current Pyrozo variant painted by the shared palette slot.
        Cave::Entity::Type getPyrozoType() const { return m_pyrozoType; }

        /// @brief Switch the Pyrozo palette slot to a variant and select it.
        void setPyrozoType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the shared Angel/Chaos slot.
        bool isAngelSlot(const int& x, const int& y) const;

        /// @brief Current Angel-slot monster painted by the shared palette cell.
        Cave::Entity::Type getAngelType() const { return m_angelType; }

        /// @brief Switch the Angel palette slot to Angel or Chaos and select it.
        void setAngelType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the shared Singer slot.
        bool isSingerSlot(const int& x, const int& y) const;

        Cave::Entity::Type getSingerType() const { return m_singerType; }

        void setSingerType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the shared Soul/Soul Bullet slot.
        bool isSoulSlot(const int& x, const int& y) const;

        /// @brief Current Soul-slot monster painted by the shared palette cell.
        Cave::Entity::Type getSoulType() const { return m_soulType; }

        /// @brief Switch the Soul palette slot to Soul or Soul Bullet and select it.
        void setSoulType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the Dirt slot.
        bool isDirtSlot(const int& x, const int& y) const;

        /// @brief Current Dirt-slot tile (always Dirt).
        Cave::Entity::Type getDirtType() const { return m_dirtType; }

        /// @brief Select the Dirt palette slot.
        void setDirtType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the shared Moss/Rose slot.
        bool isMossSlot(const int& x, const int& y) const;

        /// @brief Current Moss-slot tile painted by the shared palette cell.
        Cave::Entity::Type getMossType() const { return m_mossType; }

        /// @brief Switch the Moss palette slot to Moss or Rose and select it.
        void setMossType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the shared Sand/Stone slot.
        bool isSandSlot(const int& x, const int& y) const;

        /// @brief Current Sand-slot tile painted by the shared palette cell.
        Cave::Entity::Type getSandType() const { return m_sandType; }

        /// @brief Switch the Sand palette slot to Sand or Stone and select it.
        void setSandType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the shared Jimlin slot.
        bool isJimlinSlot(const int& x, const int& y) const;

        /// @brief Current Jimlin variant painted by the shared palette slot.
        Cave::Entity::Type getJimlinType() const { return m_jimlinType; }

        /// @brief Switch the Jimlin palette slot to a variant and select it.
        void setJimlinType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the shared Gate/Private Gate slot.
        bool isGateSlot(const int& x, const int& y) const;

        /// @brief Current gate variant painted by the shared palette slot.
        Cave::Entity::Type getGateType() const { return m_gateType; }

        /// @brief Switch the Gate palette slot to a variant and select it.
        void setGateType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the shared Jimlin Block/Vault Button/Dock slot.
        bool isJimlinBlockSlot(const int& x, const int& y) const;

        /// @brief Current block-slot variant painted by the shared palette cell.
        Cave::Entity::Type getJimlinBlockType() const { return m_jimlinBlockType; }

        /// @brief Switch the Jimlin Block palette slot to a variant and select it.
        void setJimlinBlockType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the shared Jimlin Ship/King Ship slot.
        bool isJimlinShipSlot(const int& x, const int& y) const;

        /// @brief Current ship variant painted by the shared palette slot.
        Cave::Entity::Type getJimlinShipType() const { return m_jimlinShipType; }

        /// @brief Switch the Jimlin Ship palette slot to a variant and select it.
        void setJimlinShipType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the shared Space/cosmic slot.
        bool isSpaceSlot(const int& x, const int& y) const;

        /// @brief Current Space-slot tile painted by the shared palette cell.
        Cave::Entity::Type getSpaceSlotType() const { return m_spaceSlotType; }

        /// @brief Switch the Space palette slot to empty space or a cosmic.
        void setSpaceSlotType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the Genom slot.
        bool isGenomSlot(const int& x, const int& y) const;

        /// @brief True if this palette cell is the Fish slot.
        bool isFishSlot(const int& x, const int& y) const;

        /// @brief True if this palette cell is the shared Hive Matriarch/Larva slot.
        bool isHiveMatriarchSlot(const int& x, const int& y) const;
        Cave::Entity::Type getHiveMatriarchType() const { return m_hiveMatriarchType; }
        void setHiveMatriarchType(Cave::Entity::Type type);

        /// @brief True if this palette cell is the shared Hive Wall building slot.
        bool isHiveWallSlot(const int& x, const int& y) const;
        Cave::Entity::Type getHiveWallType() const { return m_hiveWallType; }
        void setHiveWallType(Cave::Entity::Type type);

        /// @brief When true, each placed Genom gets a fresh randomLook().
        bool getGenomRandomize() const { return m_genomRandomize; }
        void setGenomRandomize(bool randomize);

        /// @brief Packed look used when randomize is off (and shown on the palette icon).
        int getGenomLook() const { return m_genomLook; }
        void setGenomLook(int look);

        /// @brief Exclusive movement behaviour for placed Genoms (Genom::MOVE_*).
        int getGenomMovement() const { return m_genomMove; }
        void setGenomMovement(int move);

        /// @brief When false, placed Genoms neither breed nor get courted.
        bool getGenomCanBreed() const { return m_genomCanBreed; }
        void setGenomCanBreed(bool enabled);

        /// @brief When true, placed Genoms leave diamond explosions on death.
        bool getGenomDropsDiamonds() const { return m_genomDropsDiamonds; }
        void setGenomDropsDiamonds(bool enabled);

        /// @brief Current look drawn on the Genom palette cell (custom or random sample).
        int getGenomPaletteLook() const;

        /// @brief Movement shown in the Genom props popup (custom or random sample).
        int getGenomPaletteMovement() const;

        /// @brief Breeding flag shown in the Genom props popup (custom or random sample).
        bool getGenomPaletteCanBreed() const;

        /// @brief Diamond-drop flag shown in the Genom props popup (custom or random sample).
        bool getGenomPaletteDropsDiamonds() const;

        /// @brief When true, each placed Fish gets a fresh randomLook().
        bool getFishRandomize() const { return m_fishRandomize; }
        void setFishRandomize(bool randomize);

        /// @brief Packed look used when randomize is off (and shown on the palette icon).
        int getFishLook() const { return m_fishLook; }
        void setFishLook(int look);

        /// @brief Current look drawn on the Fish palette cell (custom or random sample).
        int getFishPaletteLook() const;

        /// @brief When true, each placed Pet gets a fresh randomLook().
        bool getPetRandomize() const { return m_petRandomize; }
        void setPetRandomize(bool randomize);

        /// @brief Packed look used when randomize is off (and shown on the palette icon).
        int getPetLook() const { return m_petLook; }
        void setPetLook(int look);

        /// @brief Current look drawn on the Pet palette cell (custom or random sample).
        int getPetPaletteLook() const;

        /// @brief Right-click: if over a variant palette slot, select it and return true.
        bool handleRightClick(sf::Vector2f vp, float panelX, float toolbarH);

        /// @brief Return a fresh instance of the currently selected entity.
        Cave::Entity::Base getSelectedEntity();

        /// @brief Return the type of the currently selected entity.
        Cave::Entity::Type getSelectedType() const;

        /// @brief Map a palette grid position to the corresponding entity type.
        /// @param x Column (0–2). @param y Row (0–19).
        Cave::Entity::Type getType(const int& x, const int& y) const;

        /// @brief Display name for a palette cell (current variant for multi-type slots).
        std::string getPaletteSlotName(const int& x, const int& y) const;

        /// @brief Hit-test a virtual-screen point against a filled palette cell.
        bool getPaletteSlotAt(sf::Vector2f vp, float panelX, float toolbarH,
            int& outX, int& outY) const;

        /// @brief Construct a fresh entity instance for the given type.
        Cave::Entity::Base getNewEntity(Cave::Entity::Type type);

        // ----------------------------------------------------------------------------------
        // Update & input
        // ----------------------------------------------------------------------------------

        /**
         * @brief Update panel layout, animations, coordinate display, and minimap.
         *
         * @param panelCamera  Camera used to position all panel elements on screen.
         * @param caveCamera   Optional cave camera; used to draw the minimap viewport rect.
         * @param map          Optional live cave map; used to rebuild the minimap tiles.
         * @param animate      When false, entity animations in the palette are paused.
         */
        void update(const Camera& panelCamera, const Camera* caveCamera = nullptr, const Cave::Map* map = nullptr, bool animate = true, Cave::FillMode fillMode = Cave::FillMode::Rectangle);

        /**
         * @brief Handle a left mouse button press inside the panel area.
         *
         * Dispatches to entity selection, fill mode buttons, or the test button
         * depending on where the click landed.
         *
         * @param vp      Mouse position in virtual screen coordinates.
         * @param panelX  X offset of the panel within the virtual screen.
         * @param toolbarH Height of the toolbar strip above the panel.
         */
        void handleClick(sf::Vector2f vp, float panelX, float toolbarH);

        /**
         * @brief Drag the palette scrollbar thumb, if it is currently held.
         */
        void handleDrag(sf::Vector2f vp, float panelX, float toolbarH);

        /**
         * @brief Scroll the entity palette up or down.
         * @param delta Positive to scroll up, negative to scroll down.
         */
        void handleScroll(float delta);

        /// @brief Handle a left mouse button release (resets the test button and scrollbar drag).
        void handleRelease();

        /**
         * @brief Test whether a virtual-screen position falls inside the minimap,
         *        and if so return the corresponding cave-world coordinate.
         *
         * @param vp         Mouse position in virtual screen coordinates.
         * @param panelX     X offset of the panel within the virtual screen.
         * @param toolbarH   Height of the toolbar strip above the panel.
         * @param outCavePos Receives the cave-world position if the hit test passes.
         * @return true if vp is inside the minimap bounds, false otherwise.
         */
        bool getMinimapCavePos(sf::Vector2f vp, float panelX, float toolbarH, sf::Vector2f& outCavePos) const;

        // ----------------------------------------------------------------------------------
        // Coordinate display
        // ----------------------------------------------------------------------------------

        /**
         * @brief Set the tile coordinate shown in the coordinate display.
         * @param x Tile column under the mouse cursor.
         * @param y Tile row under the mouse cursor.
         */
        void setMouseTile(int x, int y);

        // ----------------------------------------------------------------------------------
        // Getters
        // ----------------------------------------------------------------------------------

        /// @brief Return the active fill mode index (0 = single, 1 = row, 2 = rect, 3 = select).
        int getFillSelected() const { return m_fillSelected; }

        /// @brief True when the copy/paste selection tool is active.
        bool isSelectTool() const { return m_fillSelected == 3; }

        /// @brief Tile column last reported under the cave cursor.
        int getMouseTileX() const { return m_mouseTileX; }

        /// @brief Tile row last reported under the cave cursor.
        int getMouseTileY() const { return m_mouseTileY; }

    private:

        // ----------------------------------------------------------------------------------
        // Drawing
        // ----------------------------------------------------------------------------------

        /// @brief Draw all panel elements to the render target.
        virtual void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

        // ----------------------------------------------------------------------------------
        // Minimap helpers
        // ----------------------------------------------------------------------------------

        /// @brief Rebuild the minimap vertex array from the current cave map entities.
        /// @param map The live cave map to read entity types from.
        void rebuildMinimap(const Cave::Map& map);

        /// @brief Return the minimap tile sheet index for the given entity type.
        /// @param type The entity type to look up.
        static int miniTileIndex(Cave::Entity::Type type);

        // ----------------------------------------------------------------------------------
        // Entity picker members
        // ----------------------------------------------------------------------------------

        /// @brief Tile renderer used to draw the 3×10 entity palette.
        Renderer::TileRenderer    m_tileRenderer;

        /// @brief Elixir color-wave post-FX for the palette slot (mutable for const draw).
        mutable sf::Shader                    m_elixirWaveShader;
        mutable std::optional<sf::RenderTexture> m_elixirSlotRt;
        mutable std::optional<sf::RenderTexture> m_elixirMaskRt;
        mutable std::optional<sf::RenderTexture> m_elixirWaveRt;
        bool                                  m_elixirWaveOk = false;

        /// @brief Grey background rectangle behind the entity palette.
        sf::RectangleShape        m_background;

        /// @brief Yellow outline box drawn over the currently selected palette cell.
        sf::RectangleShape        m_selectedBox;

        /// @brief Grid position of the currently selected palette cell.
        sf::Vector2i              m_selectedPosition = { 0, 0 };

        /// @brief Live entity instances for each palette cell, used for animation.
        std::map<Cave::Entity::Type, Cave::Entity::Base> m_entities;

        /// @brief The currently selected entity type.
        Cave::Entity::Type        m_selectedType = Cave::Entity::Type::Space;
        Cave::Entity::Type        m_spaceSlotType = Cave::Entity::Type::Space;
        Cave::Entity::Type        m_pegulType    = Cave::Entity::Type::PegulNormo;
        Cave::Entity::Type        m_fusionType   = Cave::Entity::Type::Fusion1;
        Cave::Entity::Type        m_pyrozoType   = Cave::Entity::Type::Pyrozo;
        Cave::Entity::Type        m_angelType      = Cave::Entity::Type::Angel;
        Cave::Entity::Type        m_singerType     = Cave::Entity::Type::SingerDoor;
        Cave::Entity::Type        m_soulType     = Cave::Entity::Type::Soul;
        Cave::Entity::Type        m_dirtType     = Cave::Entity::Type::Dirt;
        Cave::Entity::Type        m_mossType     = Cave::Entity::Type::Moss;
        Cave::Entity::Type        m_sandType     = Cave::Entity::Type::Sand;
        Cave::Entity::Type        m_jimlinType   = Cave::Entity::Type::Jimlin1;
        Cave::Entity::Type        m_gateType     = Cave::Entity::Type::Gate;
        Cave::Entity::Type        m_jimlinBlockType = Cave::Entity::Type::JimlinBlock;
        Cave::Entity::Type        m_jimlinShipType = Cave::Entity::Type::JimlinShipInactive;
        Cave::Entity::Type        m_hiveMatriarchType = Cave::Entity::Type::HiveMatriarch;
        Cave::Entity::Type        m_hiveWallType = Cave::Entity::Type::HiveWall;

        /// @brief Genom palette: randomize-on-place vs fixed packed look / movement.
        bool                      m_genomRandomize = true;
        int                       m_genomLook = 0;
        int                       m_genomMove = Cave::Entity::Genom::MOVE_WANDER;
        bool                      m_genomCanBreed = true;
        bool                      m_genomDropsDiamonds = true;

        void syncGenomPaletteEntity();

        /// @brief Fish palette: randomize-on-place vs fixed packed look.
        bool                      m_fishRandomize = true;
        int                       m_fishLook = 0;

        void syncFishPaletteEntity();

        /// @brief Pet palette: randomize-on-place vs fixed packed look.
        bool                      m_petRandomize = true;
        int                       m_petLook = 0;

        void syncPetPaletteEntity();

        /// @brief Tick counter that drives palette entity animation.
        Utils::TickCounter        m_TickCounter  = Utils::TickCounter();

        /// @brief Current scroll row offset for the entity palette.
        int                       m_scrollRow    = 0;
        static constexpr int      TOTAL_PALETTE_ROWS   = 43;
        static constexpr int      VISIBLE_PALETTE_ROWS = 10;
        static constexpr int      MAX_SCROLL_ROW       = TOTAL_PALETTE_ROWS - VISIBLE_PALETTE_ROWS;

        static constexpr float    PALETTE_W            = 104.f;
        static constexpr float    PALETTE_H            = 342.f;
        static constexpr float    SB_THICK             = 16.f;

        /// @brief Win95 scrollbar art used beside the entity palette.
        sf::Texture               m_sbTex;
        std::optional<sf::Sprite> m_sbArrUp, m_sbArrDown, m_sbThumb, m_sbBgTile;
        bool                      m_sbDragging     = false;
        float                     m_sbDragOffsetY  = 0.f;

        void setScrollRow(int row);
        float scrollbarThumbHeight() const;
        float scrollbarThumbY() const;

        // ----------------------------------------------------------------------------------
        // Builder menu area
        // ----------------------------------------------------------------------------------

        /// @brief Grey background rectangle for the area below the palette.
        sf::RectangleShape        m_builderMenu;

        // ----------------------------------------------------------------------------------
        // Minimap members
        // ----------------------------------------------------------------------------------

        /// @brief Vertex array of coloured 2×2 quads representing the cave tiles.
        sf::VertexArray           m_minimapVerts;

        /// @brief Top-left position of the viewport rectangle drawn over the minimap.
        sf::Vector2f              m_minimapViewPos;

        /// @brief Size of the viewport rectangle drawn over the minimap.
        sf::Vector2f              m_minimapViewSize;

        /// @brief Dimensions of the cave currently shown in the minimap.
        int m_minimapMapW = 50;
        int m_minimapMapH = 30;

        // ----------------------------------------------------------------------------------
        // Coordinate display members
        // ----------------------------------------------------------------------------------

        /// @brief Unified white background behind the entire coordinate display.
        std::optional<sf::Sprite> m_cordsBackground;

        /// @brief "X:" label sprite (shifts left when X coordinate is 3 digits).
        std::optional<sf::Sprite> m_cordsLabelX;

        /// @brief "Y:" label sprite (always at a fixed position).
        std::optional<sf::Sprite> m_cordsLabelY;

        /// @brief Digit sprites for the X coordinate (hundreds, tens, units).
        std::optional<sf::Sprite> m_digitX0, m_digitX1, m_digitX2;

        /// @brief Digit sprites for the Y coordinate (tens, units, hundreds).
        std::optional<sf::Sprite> m_digitY0, m_digitY1, m_digitY2;

        /// @brief Tile column currently under the mouse cursor.
        int m_mouseTileX = 0;

        /// @brief Tile row currently under the mouse cursor.
        int m_mouseTileY = 0;

        // ----------------------------------------------------------------------------------
        // Button members
        // ----------------------------------------------------------------------------------

        /// @brief Sprite for the Test button (normal and pressed frames).
        std::optional<sf::Sprite> m_testBtn;

        /// @brief Font used to label the Simulate button.
        sf::Font m_simFont;

        /// @brief "Simulate" label drawn on the toggle button.
        std::optional<sf::Text> m_simLabel;

        /// @brief True while the Simulate button is held down.
        bool m_simPressed = false;

        /// @brief Sprites for the three fill mode buttons (single / row / rect).
        std::optional<sf::Sprite> m_fillBtnL, m_fillBtnC, m_fillBtnR;

        /// @brief Selection tool button under the fill modes.
        std::optional<sf::Sprite> m_selectBtn;

        /// @brief Active fill mode: 0 = single tile, 1 = row, 2 = rectangle, 3 = select.
        int  m_fillSelected = 0;

        /// @brief True while the test button is held down (shows pressed frame).
        bool m_testPressed  = false;

        // ----------------------------------------------------------------------------------
        // Owner
        // ----------------------------------------------------------------------------------

        /// @brief Pointer to the owning Editor instance.
        ::Editor* m_editor;
    };
}
