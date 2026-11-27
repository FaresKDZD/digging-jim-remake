#pragma once

#include "Cave/Map/Map.h"
#include "Cave/Properties/Properties.h"
#include <SFML/System/Vector2.hpp>
#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Survival {

/// @brief Chunk size in tiles (square).
constexpr int CHUNK_SIZE = 16;

/// @brief Loaded playfield width in tiles (multiple of CHUNK_SIZE).
constexpr int VIEW_W = 64;

/// @brief Loaded playfield height in tiles (multiple of CHUNK_SIZE).
constexpr int VIEW_H = 48;

/// @brief Recenter when Jim is within this many tiles of a loaded edge.
constexpr int STREAM_MARGIN = 12;

/// @brief World-tile spacing between structure placement candidates.
constexpr int STRUCTURE_SPACING = 72;

/// @brief Chance per 1000 candidate cells to place a structure.
constexpr int STRUCTURE_CHANCE_PER_THOUSAND = 90;

struct ChunkKey {
    int x = 0;
    int y = 0;

    bool operator==(const ChunkKey& o) const { return x == o.x && y == o.y; }
};

struct ChunkKeyHash {
    size_t operator()(const ChunkKey& k) const {
        return (static_cast<size_t>(static_cast<uint32_t>(k.x)) << 32)
            ^ static_cast<size_t>(static_cast<uint32_t>(k.y));
    }
};

/// @brief A prebuilt .cav cave stamped into the open world.
struct StructureTemplate {
    std::string name;
    int width = 0;
    int height = 0;
    std::vector<char> tiles;
};

/**
 * @brief Infinite dirt open world with chunk streaming and disk persistence.
 *
 * The live Cave::Map holds only VIEW_W x VIEW_H tiles. When Jim nears an edge,
 * the current window is written to chunk files and a new window is assembled.
 */
class World {
public:
    explicit World(std::filesystem::path root);

    const std::filesystem::path& root() const { return m_root; }
    int originX() const { return m_originX; }
    int originY() const { return m_originY; }
    uint32_t seed() const { return m_seed; }

    /// @brief Player tile coords relative to spawn (start = 0,0). X?right, Y?up.
    sf::Vector2i playerDisplayCoords(const Cave::Map& map) const;

    /// @brief Create a fresh dirt world and spawn Jim at the window centre.
    void startNew(Cave::Map& map, Game* game);

    /// @brief Load meta + chunks and spawn at the saved Jim world position.
    bool load(Cave::Map& map, Game* game);

    /// @brief Flush the live window and meta to disk.
    void save(Cave::Map& map, Game* game);

    /**
     * @brief Stream / recenter the loaded window around Jim when needed.
     * @return Camera shift in pixels to apply after a stream (keeps the view stable).
     */
    sf::Vector2f updateStreaming(Cave::Map& map, Game* game);

    /// @brief After death: re-enter play at the spawn cell (keeps dug terrain).
    void respawn(Cave::Map& map, Game* game);

    static std::vector<std::string> listSaveSlots(const std::filesystem::path& savesRoot);
    static std::filesystem::path survivalRoot();
    static std::filesystem::path defaultSavesRoot();
    static std::filesystem::path structuresRoot();
    static std::filesystem::path makeNewSlotPath();

private:
    Cave::Properties makeProperties() const;
    void loadStructures();
    /// @brief Deterministic tile id for a world cell (dirt / boulder / diamond).
    char generateTile(int worldX, int worldY) const;
    void stampStructuresIntoChunk(int cx, int cy, std::vector<char>& data) const;
    std::vector<char> generateChunk(int cx, int cy) const;
    std::vector<char> loadOrCreateChunk(int cx, int cy);
    void writeChunk(int cx, int cy, const std::vector<char>& data);
    void exportWindowToChunks(Cave::Map& map);
    /// @brief Persist only chunks that leave the loaded window when origin moves.
    void exportUnloadingChunks(Cave::Map& map, int newOriginX, int newOriginY);
    std::vector<char> assembleWindow() const;
    std::vector<char> assembleWindowAt(int originX, int originY) const;
    void placeStartDoor(std::vector<char>& tiles, int localX, int localY) const;
    void enterAtJim(Cave::Map& map, Game* game, int jimWorldX, int jimWorldY, bool keepInventory);
    void writeMeta(Game* game) const;
    bool readMeta(Game* game);
    void desiredOriginForJim(int jimWorldX, int jimWorldY, int& outOriginX, int& outOriginY) const;
    bool chunkInWindow(int cx, int cy, int originX, int originY) const;

    std::filesystem::path m_root;
    uint32_t m_seed = 0;
    int m_originX = 0;
    int m_originY = 0;
    int m_spawnWorldX = VIEW_W / 2;
    int m_spawnWorldY = VIEW_H / 2;
    int m_jimWorldX = VIEW_W / 2;
    int m_jimWorldY = VIEW_H / 2;
    int m_maxStructureW = 0;
    int m_maxStructureH = 0;
    std::vector<StructureTemplate> m_structures;
    mutable std::unordered_map<ChunkKey, std::vector<char>, ChunkKeyHash> m_cache;
};

} // namespace Survival
