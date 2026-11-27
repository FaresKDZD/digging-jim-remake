#include "Survival/World.h"
#include "Cave/Manager/File.h"
#include "Game/Game.h"
#include "Game/Signal.h"
#include <algorithm>
#include <fstream>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <random>
#include <system_error>

namespace Survival {
namespace {

constexpr uint32_t kMetaMagicV1 = 0x53564C31; // SVL1
constexpr uint32_t kMetaMagic = 0x53564C32;   // SVL2 (adds world seed)

constexpr char kTileSpace = 0;
constexpr char kTileDirt = 1;
constexpr char kTileBoulder = 2;
constexpr char kTileDiamond = 3;

// Rough scatter rates per 1000 dirt cells (seeded, deterministic).
constexpr int kDiamondPerThousand = 18;
constexpr int kBoulderPerThousand = 90;
constexpr int kSpawnClearRadius = 2;

int floorDiv(int a, int b) {
    const int q = a / b;
    const int r = a % b;
    if ((r != 0) && ((r < 0) != (b < 0)))
        return q - 1;
    return q;
}

uint32_t hash2(uint32_t seed, int x, int y) {
    uint32_t h = seed;
    h ^= static_cast<uint32_t>(x) * 0x9E3779B1u;
    h ^= static_cast<uint32_t>(y) * 0x85EBCA6Bu;
    h *= 0xC2B2AE35u;
    h ^= h >> 16;
    h *= 0x27D4EB2Du;
    h ^= h >> 15;
    return h;
}

} // namespace

World::World(std::filesystem::path root)
    : m_root(std::move(root))
{
    loadStructures();
}

sf::Vector2i World::playerDisplayCoords(const Cave::Map& map) const {
    const int jim = map.jimIndex();
    if (jim == OUT_OF_BOUNDS_INDEX)
        return { 0, 0 };
    const int wx = m_originX + (jim % map.width);
    const int wy = m_originY + (jim / map.width);
    // X increases right; Y increases up (world Y grows downward in map storage).
    return { wx - m_spawnWorldX, m_spawnWorldY - wy };
}

std::filesystem::path World::survivalRoot() {
    return std::filesystem::path("./survival");
}

std::filesystem::path World::defaultSavesRoot() {
    return survivalRoot() / "saves";
}

std::filesystem::path World::structuresRoot() {
    return survivalRoot() / "structures";
}

std::filesystem::path World::makeNewSlotPath() {
    const auto root = defaultSavesRoot();
    std::error_code ec;
    std::filesystem::create_directories(root, ec);
    std::filesystem::create_directories(structuresRoot(), ec);
    const auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
    return root / ("world_" + std::to_string(stamp));
}

void World::loadStructures() {
    m_structures.clear();
    m_maxStructureW = 0;
    m_maxStructureH = 0;

    const auto dir = structuresRoot();
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    if (!std::filesystem::exists(dir, ec))
        return;

    // Cave::File::loadFromFile concatenates directory + filename — needs trailing slash.
    const std::string dirStr = (dir / "").string();

    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (!entry.is_regular_file(ec) || entry.path().extension() != ".cav")
            continue;
        try {
            const Cave::File file = Cave::File::loadFromFile(dirStr, entry.path().filename().string());
            for (size_t i = 0; i < file.caves.size(); ++i) {
                const auto& cave = file.caves[i];
                const int w = static_cast<int>(cave.properties.width);
                const int h = static_cast<int>(cave.properties.height);
                if (w <= 0 || h <= 0 || static_cast<int>(cave.tileData.size()) < w * h)
                    continue;
                StructureTemplate st;
                st.name = file.filename + "#" + std::to_string(i);
                st.width = w;
                st.height = h;
                st.tiles.assign(cave.tileData.begin(), cave.tileData.begin() + (w * h));
                m_maxStructureW = std::max(m_maxStructureW, w);
                m_maxStructureH = std::max(m_maxStructureH, h);
                m_structures.push_back(std::move(st));
            }
        }
        catch (const std::exception& e) {
            std::cerr << "Survival structure skip " << entry.path().filename().string()
                << ": " << e.what() << std::endl;
        }
    }
}

std::vector<std::string> World::listSaveSlots(const std::filesystem::path& savesRoot) {
    std::vector<std::string> out;
    std::error_code ec;
    if (!std::filesystem::exists(savesRoot, ec))
        return out;
    for (const auto& entry : std::filesystem::directory_iterator(savesRoot, ec)) {
        if (!entry.is_directory(ec))
            continue;
        if (std::filesystem::exists(entry.path() / "meta.bin", ec))
            out.push_back(entry.path().filename().string());
    }
    std::sort(out.begin(), out.end());
    return out;
}

Cave::Properties World::makeProperties() const {
    Cave::Properties p{};
    p.width = static_cast<uint32_t>(VIEW_W);
    p.height = static_cast<uint32_t>(VIEW_H);
    p.plasmaGrowthSpeed = 0;
    p.time = TIME_MAX;
    p.quota = 0;
    p.diamondValue = 10;
    p.extraDiamondValue = 15;
    p.amoebaGrowthSpeed = 0;
    p.amoebaGrowthMax = 0;
    p.magicWallTime = 0;
    p.hue = 100;
    p.sat = 100;
    p.lum = 100;
    p.chumGrowthSpeed = 0;
    p.unlimitedTime = true;
    p.lavaGrowthSpeed = 0;
    p.planktonGrowthMax = 0;
    p.mossGrowthSpeed = 0;
    p.roseFrequency = 10;
    p.genomMutations = 50;
    return p;
}

char World::generateTile(int worldX, int worldY) const {
    // Keep a clear dirt pocket around spawn so Jim is not crushed on start.
    const int dx = worldX - m_spawnWorldX;
    const int dy = worldY - m_spawnWorldY;
    if (std::abs(dx) <= kSpawnClearRadius && std::abs(dy) <= kSpawnClearRadius)
        return kTileDirt;

    const uint32_t roll = hash2(m_seed, worldX, worldY) % 1000u;
    if (roll < static_cast<uint32_t>(kDiamondPerThousand))
        return kTileDiamond;
    if (roll < static_cast<uint32_t>(kDiamondPerThousand + kBoulderPerThousand))
        return kTileBoulder;
    return kTileDirt;
}

void World::stampStructuresIntoChunk(int cx, int cy, std::vector<char>& data) const {
    if (m_structures.empty() || m_maxStructureW <= 0 || m_maxStructureH <= 0)
        return;

    const int baseX = cx * CHUNK_SIZE;
    const int baseY = cy * CHUNK_SIZE;
    const int gx0 = floorDiv(baseX - m_maxStructureW + 1, STRUCTURE_SPACING);
    const int gx1 = floorDiv(baseX + CHUNK_SIZE - 1, STRUCTURE_SPACING);
    const int gy0 = floorDiv(baseY - m_maxStructureH + 1, STRUCTURE_SPACING);
    const int gy1 = floorDiv(baseY + CHUNK_SIZE - 1, STRUCTURE_SPACING);

    for (int gy = gy0; gy <= gy1; ++gy) {
        for (int gx = gx0; gx <= gx1; ++gx) {
            const uint32_t h = hash2(m_seed ^ 0x51F15EEDu, gx, gy);
            if (static_cast<int>(h % 1000u) >= STRUCTURE_CHANCE_PER_THOUSAND)
                continue;

            const StructureTemplate& st = m_structures[h % m_structures.size()];
            const int slackX = std::max(1, STRUCTURE_SPACING - st.width);
            const int slackY = std::max(1, STRUCTURE_SPACING - st.height);
            const int originX = gx * STRUCTURE_SPACING + static_cast<int>((h >> 3) % static_cast<uint32_t>(slackX));
            const int originY = gy * STRUCTURE_SPACING + static_cast<int>((h >> 11) % static_cast<uint32_t>(slackY));

            for (int ly = 0; ly < st.height; ++ly) {
                for (int lx = 0; lx < st.width; ++lx) {
                    const int wx = originX + lx;
                    const int wy = originY + ly;
                    if (wx < baseX || wy < baseY || wx >= baseX + CHUNK_SIZE || wy >= baseY + CHUNK_SIZE)
                        continue;

                    const int sdx = wx - m_spawnWorldX;
                    const int sdy = wy - m_spawnWorldY;
                    if (std::abs(sdx) <= kSpawnClearRadius && std::abs(sdy) <= kSpawnClearRadius)
                        continue;

                    char tile = st.tiles[static_cast<size_t>(ly * st.width + lx)];
                    // Don't drop start doors / Jim into the open world.
                    if (tile == 13)
                        tile = kTileDirt;
                    const int local = (wy - baseY) * CHUNK_SIZE + (wx - baseX);
                    data[static_cast<size_t>(local)] = tile;
                }
            }
        }
    }
}

std::vector<char> World::generateChunk(int cx, int cy) const {
    std::vector<char> data(static_cast<size_t>(CHUNK_SIZE * CHUNK_SIZE), kTileDirt);
    const int baseX = cx * CHUNK_SIZE;
    const int baseY = cy * CHUNK_SIZE;
    for (int ly = 0; ly < CHUNK_SIZE; ++ly) {
        for (int lx = 0; lx < CHUNK_SIZE; ++lx) {
            data[static_cast<size_t>(ly * CHUNK_SIZE + lx)] =
                generateTile(baseX + lx, baseY + ly);
        }
    }
    stampStructuresIntoChunk(cx, cy, data);
    return data;
}

std::vector<char> World::loadOrCreateChunk(int cx, int cy) {
    const ChunkKey key{ cx, cy };
    auto it = m_cache.find(key);
    if (it != m_cache.end())
        return it->second;

    const auto path = m_root / ("c_" + std::to_string(cx) + "_" + std::to_string(cy) + ".bin");
    std::error_code ec;
    if (std::filesystem::exists(path, ec)) {
        std::ifstream in(path, std::ios::binary);
        std::vector<char> data(static_cast<size_t>(CHUNK_SIZE * CHUNK_SIZE), kTileDirt);
        if (in)
            in.read(data.data(), static_cast<std::streamsize>(data.size()));
        m_cache.emplace(key, data);
        return data;
    }

    auto data = generateChunk(cx, cy);
    m_cache.emplace(key, data);
    return data;
}

void World::writeChunk(int cx, int cy, const std::vector<char>& data) {
    std::error_code ec;
    std::filesystem::create_directories(m_root, ec);
    const auto path = m_root / ("c_" + std::to_string(cx) + "_" + std::to_string(cy) + ".bin");
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out)
        return;
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    m_cache[ChunkKey{ cx, cy }] = data;
}

void World::exportWindowToChunks(Cave::Map& map) {
    const auto tiles = map.exportTileData();
    if (static_cast<int>(tiles.size()) != VIEW_W * VIEW_H)
        return;

    const int c0x = floorDiv(m_originX, CHUNK_SIZE);
    const int c0y = floorDiv(m_originY, CHUNK_SIZE);
    const int chunksX = VIEW_W / CHUNK_SIZE;
    const int chunksY = VIEW_H / CHUNK_SIZE;

    for (int cy = 0; cy < chunksY; ++cy) {
        for (int cx = 0; cx < chunksX; ++cx) {
            std::vector<char> chunk(static_cast<size_t>(CHUNK_SIZE * CHUNK_SIZE), static_cast<char>(1));
            for (int ly = 0; ly < CHUNK_SIZE; ++ly) {
                for (int lx = 0; lx < CHUNK_SIZE; ++lx) {
                    const int wx = cx * CHUNK_SIZE + lx;
                    const int wy = cy * CHUNK_SIZE + ly;
                    chunk[static_cast<size_t>(ly * CHUNK_SIZE + lx)] =
                        tiles[static_cast<size_t>(wy * VIEW_W + wx)];
                }
            }
            writeChunk(c0x + cx, c0y + cy, chunk);
        }
    }
}

std::vector<char> World::assembleWindowAt(int originX, int originY) const {
    std::vector<char> tiles(static_cast<size_t>(VIEW_W * VIEW_H), static_cast<char>(1));
    const int c0x = floorDiv(originX, CHUNK_SIZE);
    const int c0y = floorDiv(originY, CHUNK_SIZE);
    const int chunksX = VIEW_W / CHUNK_SIZE;
    const int chunksY = VIEW_H / CHUNK_SIZE;

    for (int cy = 0; cy < chunksY; ++cy) {
        for (int cx = 0; cx < chunksX; ++cx) {
            auto& self = const_cast<World&>(*this);
            const auto chunk = self.loadOrCreateChunk(c0x + cx, c0y + cy);
            for (int ly = 0; ly < CHUNK_SIZE; ++ly) {
                for (int lx = 0; lx < CHUNK_SIZE; ++lx) {
                    const int wx = cx * CHUNK_SIZE + lx;
                    const int wy = cy * CHUNK_SIZE + ly;
                    tiles[static_cast<size_t>(wy * VIEW_W + wx)] =
                        chunk[static_cast<size_t>(ly * CHUNK_SIZE + lx)];
                }
            }
        }
    }
    return tiles;
}

std::vector<char> World::assembleWindow() const {
    return assembleWindowAt(m_originX, m_originY);
}

bool World::chunkInWindow(int cx, int cy, int originX, int originY) const {
    const int c0x = floorDiv(originX, CHUNK_SIZE);
    const int c0y = floorDiv(originY, CHUNK_SIZE);
    const int chunksX = VIEW_W / CHUNK_SIZE;
    const int chunksY = VIEW_H / CHUNK_SIZE;
    return cx >= c0x && cy >= c0y && cx < c0x + chunksX && cy < c0y + chunksY;
}

void World::exportUnloadingChunks(Cave::Map& map, int newOriginX, int newOriginY) {
    const auto tiles = map.exportTileData();
    if (static_cast<int>(tiles.size()) != VIEW_W * VIEW_H)
        return;

    const int c0x = floorDiv(m_originX, CHUNK_SIZE);
    const int c0y = floorDiv(m_originY, CHUNK_SIZE);
    const int chunksX = VIEW_W / CHUNK_SIZE;
    const int chunksY = VIEW_H / CHUNK_SIZE;

    for (int cy = 0; cy < chunksY; ++cy) {
        for (int cx = 0; cx < chunksX; ++cx) {
            const int worldCx = c0x + cx;
            const int worldCy = c0y + cy;
            if (chunkInWindow(worldCx, worldCy, newOriginX, newOriginY))
                continue;

            std::vector<char> chunk(static_cast<size_t>(CHUNK_SIZE * CHUNK_SIZE), static_cast<char>(1));
            for (int ly = 0; ly < CHUNK_SIZE; ++ly) {
                for (int lx = 0; lx < CHUNK_SIZE; ++lx) {
                    const int wx = cx * CHUNK_SIZE + lx;
                    const int wy = cy * CHUNK_SIZE + ly;
                    chunk[static_cast<size_t>(ly * CHUNK_SIZE + lx)] =
                        tiles[static_cast<size_t>(wy * VIEW_W + wx)];
                }
            }
            writeChunk(worldCx, worldCy, chunk);
        }
    }
}

void World::placeStartDoor(std::vector<char>& tiles, int localX, int localY) const {
    if (localX < 0 || localY < 0 || localX >= VIEW_W || localY >= VIEW_H)
        return;
    tiles[static_cast<size_t>(localY * VIEW_W + localX)] = 13;
}

void World::desiredOriginForJim(int jimWorldX, int jimWorldY, int& outOriginX, int& outOriginY) const {
    outOriginX = floorDiv(jimWorldX - VIEW_W / 2, CHUNK_SIZE) * CHUNK_SIZE;
    outOriginY = floorDiv(jimWorldY - VIEW_H / 2, CHUNK_SIZE) * CHUNK_SIZE;
}

void World::enterAtJim(Cave::Map& map, Game* game, int jimWorldX, int jimWorldY, bool keepInventory) {
    desiredOriginForJim(jimWorldX, jimWorldY, m_originX, m_originY);
    m_jimWorldX = jimWorldX;
    m_jimWorldY = jimWorldY;

    auto tiles = assembleWindow();
    int localX = jimWorldX - m_originX;
    int localY = jimWorldY - m_originY;
    if (localX < 1) localX = 1;
    if (localY < 1) localY = 1;
    if (localX >= VIEW_W - 1) localX = VIEW_W - 2;
    if (localY >= VIEW_H - 1) localY = VIEW_H - 2;
    placeStartDoor(tiles, localX, localY);

    auto props = makeProperties();
    if (game)
        game->setCaveProperties(props);
    map.survivalEnterPlay(&props, tiles, keepInventory);
}

void World::writeMeta(Game* game) const {
    std::error_code ec;
    std::filesystem::create_directories(m_root, ec);
    std::ofstream out(m_root / "meta.bin", std::ios::binary | std::ios::trunc);
    if (!out)
        return;
    const uint32_t magic = kMetaMagic;
    out.write(reinterpret_cast<const char*>(&magic), 4);
    out.write(reinterpret_cast<const char*>(&m_originX), 4);
    out.write(reinterpret_cast<const char*>(&m_originY), 4);
    out.write(reinterpret_cast<const char*>(&m_jimWorldX), 4);
    out.write(reinterpret_cast<const char*>(&m_jimWorldY), 4);
    out.write(reinterpret_cast<const char*>(&m_spawnWorldX), 4);
    out.write(reinterpret_cast<const char*>(&m_spawnWorldY), 4);
    int score = game ? game->getScore() : 0;
    int lives = game ? game->getLives() : INITIAL_LIVES;
    out.write(reinterpret_cast<const char*>(&score), 4);
    out.write(reinterpret_cast<const char*>(&lives), 4);
    out.write(reinterpret_cast<const char*>(&m_seed), 4);
}

bool World::readMeta(Game* game) {
    std::ifstream in(m_root / "meta.bin", std::ios::binary);
    if (!in)
        return false;
    uint32_t magic = 0;
    in.read(reinterpret_cast<char*>(&magic), 4);
    if (magic != kMetaMagic && magic != kMetaMagicV1)
        return false;
    in.read(reinterpret_cast<char*>(&m_originX), 4);
    in.read(reinterpret_cast<char*>(&m_originY), 4);
    in.read(reinterpret_cast<char*>(&m_jimWorldX), 4);
    in.read(reinterpret_cast<char*>(&m_jimWorldY), 4);
    in.read(reinterpret_cast<char*>(&m_spawnWorldX), 4);
    in.read(reinterpret_cast<char*>(&m_spawnWorldY), 4);
    int score = 0;
    int lives = INITIAL_LIVES;
    in.read(reinterpret_cast<char*>(&score), 4);
    in.read(reinterpret_cast<char*>(&lives), 4);
    m_seed = 0;
    if (magic == kMetaMagic)
        in.read(reinterpret_cast<char*>(&m_seed), 4);
    if (game) {
        game->setScore(score);
        const int delta = lives - game->getLives();
        if (delta != 0)
            game->addLives(delta);
    }
    return static_cast<bool>(in) || in.eof();
}

void World::startNew(Cave::Map& map, Game* game) {
    m_cache.clear();
    std::error_code ec;
    std::filesystem::create_directories(m_root, ec);

    m_seed = std::random_device{}();
    if (m_seed == 0)
        m_seed = 1;

    m_originX = 0;
    m_originY = 0;
    m_spawnWorldX = VIEW_W / 2;
    m_spawnWorldY = VIEW_H / 2;
    m_jimWorldX = m_spawnWorldX;
    m_jimWorldY = m_spawnWorldY;

    if (game) {
        game->setScore(0);
        const int delta = INITIAL_LIVES - game->getLives();
        if (delta != 0)
            game->addLives(delta);
        auto props = makeProperties();
        game->setCaveProperties(props);
    }

    enterAtJim(map, game, m_jimWorldX, m_jimWorldY, false);
    save(map, game);
}

bool World::load(Cave::Map& map, Game* game) {
    m_cache.clear();
    if (!readMeta(game))
        return false;
    enterAtJim(map, game, m_jimWorldX, m_jimWorldY, false);
    return true;
}

void World::save(Cave::Map& map, Game* game) {
    const int jim = map.jimIndex();
    if (jim != OUT_OF_BOUNDS_INDEX) {
        m_jimWorldX = m_originX + (jim % map.width);
        m_jimWorldY = m_originY + (jim / map.width);
    }
    exportWindowToChunks(map);
    writeMeta(game);
}

sf::Vector2f World::updateStreaming(Cave::Map& map, Game* game) {
    const int jim = map.jimIndex();
    if (jim == OUT_OF_BOUNDS_INDEX)
        return {};

    const int localX = jim % map.width;
    const int localY = jim / map.width;
    m_jimWorldX = m_originX + localX;
    m_jimWorldY = m_originY + localY;

    const bool nearEdge =
        localX < STREAM_MARGIN
        || localY < STREAM_MARGIN
        || localX >= VIEW_W - STREAM_MARGIN
        || localY >= VIEW_H - STREAM_MARGIN;
    if (!nearEdge)
        return {};

    int nextOriginX = 0;
    int nextOriginY = 0;
    desiredOriginForJim(m_jimWorldX, m_jimWorldY, nextOriginX, nextOriginY);
    if (nextOriginX == m_originX && nextOriginY == m_originY)
        return {};

    const int tileDx = nextOriginX - m_originX;
    const int tileDy = nextOriginY - m_originY;

    // Persist chunks that are about to leave, then slide the live grid in place.
    exportUnloadingChunks(map, nextOriginX, nextOriginY);
    const auto newTiles = assembleWindowAt(nextOriginX, nextOriginY);
    map.survivalShiftWindow(tileDx, tileDy, newTiles);

    m_originX = nextOriginX;
    m_originY = nextOriginY;
    writeMeta(game);

    // Jim kept his entity; map coords slid by -tileD* — match the camera exactly.
    return {
        static_cast<float>(-tileDx * 32),
        static_cast<float>(-tileDy * 32)
    };
}

void World::respawn(Cave::Map& map, Game* game) {
    exportWindowToChunks(map);
    writeMeta(game);
    enterAtJim(map, game, m_spawnWorldX, m_spawnWorldY, false);
}

} // namespace Survival
