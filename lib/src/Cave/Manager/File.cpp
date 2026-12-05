#include "Cave/Manager/File.h"
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <algorithm>

/**
 * @brief Reads a 16-bit unsigned integer from a 2-byte array in reversed (little-endian) order.
 * @param bytes Pointer to a 2-byte array.
 * @return The parsed 16-bit unsigned integer.
 */
static uint16_t readReversedUint16(const char* bytes) {
    return static_cast<uint16_t>(
        (static_cast<unsigned char>(bytes[1]) << 8) |
        (static_cast<unsigned char>(bytes[0]))
        );
}
/**
 * @brief Reads a 32-bit unsigned integer from a 4-byte array in reversed (little-endian) order.
 * @param bytes Pointer to a 4-byte array.
 * @return The parsed 32-bit unsigned integer.
 */
static uint32_t readReversedUint32(const char* bytes) {
    return static_cast<uint32_t>(
        (static_cast<unsigned char>(bytes[3]) << 24) |
        (static_cast<unsigned char>(bytes[2]) << 16) |
        (static_cast<unsigned char>(bytes[1]) << 8) |
        (static_cast<unsigned char>(bytes[0]))
        );
}

static void writeUint32LE(std::ofstream& file, uint32_t v) {
    char bytes[4] = {};
    bytes[0] = static_cast<char>(v & 0xFF);
    bytes[1] = static_cast<char>((v >> 8) & 0xFF);
    bytes[2] = static_cast<char>((v >> 16) & 0xFF);
    bytes[3] = static_cast<char>((v >> 24) & 0xFF);
    file.write(bytes, 4);
}

template <typename Rec>
static void writePackedChunk(std::ofstream& file, const char magic[4],
    const std::vector<Cave::Data>& caves,
    std::vector<Rec> Cave::Data::* field) {
    uint32_t count = 0;
    for (const auto& cave : caves)
        count += static_cast<uint32_t>((cave.*field).size());
    if (count == 0) return;
    file.write(magic, 4);
    writeUint32LE(file, 1);
    writeUint32LE(file, count);
    for (uint16_t caveIndex = 0; caveIndex < static_cast<uint16_t>(caves.size()); ++caveIndex) {
        for (const auto& rec : caves[caveIndex].*field) {
            char bytes[8] = {};
            bytes[0] = static_cast<char>(caveIndex & 0xFF);
            bytes[1] = static_cast<char>((caveIndex >> 8) & 0xFF);
            bytes[2] = static_cast<char>(rec.index & 0xFF);
            bytes[3] = static_cast<char>((rec.index >> 8) & 0xFF);
            const uint32_t packed = static_cast<uint32_t>(rec.packed);
            bytes[4] = static_cast<char>(packed & 0xFF);
            bytes[5] = static_cast<char>((packed >> 8) & 0xFF);
            bytes[6] = static_cast<char>((packed >> 16) & 0xFF);
            bytes[7] = static_cast<char>((packed >> 24) & 0xFF);
            file.write(bytes, 8);
        }
    }
}


Cave::File Cave::File::loadFromFile(const std::string& directory, const std::string& filename) {

    std::ifstream file(directory + filename, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Unable to load cave file: " + filename);
    }

    char header[88];
    if (!file.read(header, 88)) {
        throw std::runtime_error("Unable to read header for cave file: " + filename);
    }

    if (!(header[0] == 'C' && header[1] == 'A' && header[2] == 'V' && header[3] == 'E')) {
        throw std::runtime_error("Invalid cave file (no magic): " + filename);
    }

    unsigned char numCaves = static_cast<unsigned char>(header[4]);
    if (numCaves == 0) {
        throw std::runtime_error("Invalid number of caves in cave file: " + filename);
    }

    Cave::File caveFile;
    caveFile.filename = filename;
    caveFile.caves.reserve(numCaves);

    for (int i = 0; i < numCaves; i++) {
        Cave::Properties properties{};

        char sizeBytes[4];
        if (!file.read(sizeBytes, 4)) {
            throw std::runtime_error("Could not read size for cave #" + std::to_string(i) + " in cave file: "  + filename);
        }

        uint16_t width = readReversedUint16(&sizeBytes[0]);
        uint16_t height = readReversedUint16(&sizeBytes[2]);

        if (width == 0)  width = 50;
        if (height == 0) height = 30;

        properties.width = width;
        properties.height = height;

        char propsBytes[44];
        if (!file.read(propsBytes, 44)) {
            throw std::runtime_error("Could not read properties for cave #" + std::to_string(i) + " in cave file: " + filename);
        }

        uint32_t* propsArray = reinterpret_cast<uint32_t*>(&properties.plasmaGrowthSpeed);
        for (int j = 0; j < 11; j++) {
            propsArray[j] = readReversedUint32(&propsBytes[j * 4]);
        }

        size_t tileDataCount = static_cast<size_t>(width) * static_cast<size_t>(height);
        std::vector<char> tileData(tileDataCount);

        if (!file.read(tileData.data(), tileDataCount)) {
            throw std::runtime_error("Could not read tiles for cave #" + std::to_string(i) + " in cave file: " + filename);
        }

        caveFile.caves.push_back(Cave::Data{ properties, tileData });
    }

    char magic[4] = {};
    while (file.read(magic, 4)) {
        char verBytes[4] = {};
        char countBytes[4] = {};
        if (!file.read(verBytes, 4) || !file.read(countBytes, 4)) break;
        const uint32_t count = readReversedUint32(countBytes);
        const bool isWell = magic[0] == 'W' && magic[1] == 'E' && magic[2] == 'L' && magic[3] == 'L';
        const bool isPort = magic[0] == 'P' && magic[1] == 'O' && magic[2] == 'R' && magic[3] == 'T';
        const bool isQust = magic[0] == 'Q' && magic[1] == 'U' && magic[2] == 'S' && magic[3] == 'T';
        const bool isBand = magic[0] == 'B' && magic[1] == 'A' && magic[2] == 'N' && magic[3] == 'D';
        const bool isGenm = magic[0] == 'G' && magic[1] == 'E' && magic[2] == 'N' && magic[3] == 'M';
        const bool isBubl = magic[0] == 'B' && magic[1] == 'U' && magic[2] == 'B' && magic[3] == 'L';
        const bool isWatr = magic[0] == 'W' && magic[1] == 'A' && magic[2] == 'T' && magic[3] == 'R';
        const bool isElix = magic[0] == 'E' && magic[1] == 'L' && magic[2] == 'I' && magic[3] == 'X';
        const bool isTrap = magic[0] == 'T' && magic[1] == 'R' && magic[2] == 'A' && magic[3] == 'P';
        const bool isChum = magic[0] == 'C' && magic[1] == 'H' && magic[2] == 'U' && magic[3] == 'M';
        const bool isLava = magic[0] == 'L' && magic[1] == 'A' && magic[2] == 'V' && magic[3] == 'A';
        const bool isPlan = magic[0] == 'P' && magic[1] == 'L' && magic[2] == 'A' && magic[3] == 'N';
        const bool isMoss = magic[0] == 'M' && magic[1] == 'O' && magic[2] == 'S' && magic[3] == 'S';
        const bool isRose = magic[0] == 'R' && magic[1] == 'O' && magic[2] == 'S' && magic[3] == 'E';
        const bool isGmut = magic[0] == 'G' && magic[1] == 'M' && magic[2] == 'U' && magic[3] == 'T';
        const bool isFltr = magic[0] == 'F' && magic[1] == 'L' && magic[2] == 'T' && magic[3] == 'R';
        const bool isCosm = magic[0] == 'C' && magic[1] == 'O' && magic[2] == 'S' && magic[3] == 'M';
        const bool isName = magic[0] == 'N' && magic[1] == 'A' && magic[2] == 'M' && magic[3] == 'E';
        if (isWell) {
            const uint32_t version = readReversedUint32(verBytes);
            const int recSize = (version >= 2) ? 12 : 8;
            for (uint32_t n = 0; n < count; ++n) {
                char rec[12] = {};
                if (!file.read(rec, recSize)) break;
                const uint16_t caveIndex = readReversedUint16(&rec[0]);
                if (caveIndex >= caveFile.caves.size()) continue;
                Cave::WellRecord well;
                well.index = readReversedUint16(&rec[2]);
                well.packed = static_cast<int32_t>(readReversedUint32(&rec[4]));
                well.cap = (version >= 2)
                    ? Cave::Entity::Well::clampCap(
                        static_cast<int>(readReversedUint32(&rec[8])))
                    : Cave::Entity::Well::CAP_DEFAULT;
                caveFile.caves[caveIndex].wells.push_back(well);
            }
            continue;
        }
        if (isName) {
            for (uint32_t n = 0; n < count; ++n) {
                char rec[4] = {};
                if (!file.read(rec, 4)) break;
                const uint16_t caveIndex = readReversedUint16(&rec[0]);
                const uint16_t storedLen = readReversedUint16(&rec[2]);
                const uint16_t nameLen = storedLen > 256 ? 256 : storedLen;
                std::string name(nameLen, '\0');
                if (nameLen > 0 && !file.read(name.data(), nameLen)) break;
                if (storedLen > nameLen)
                    file.ignore(static_cast<std::streamsize>(storedLen - nameLen));
                if (caveIndex < caveFile.caves.size())
                    caveFile.caves[caveIndex].name = std::move(name);
            }
            continue;
        }
        if (isCosm) {
            for (uint32_t n = 0; n < count; ++n) {
                char rec[16] = {};
                if (!file.read(rec, 16)) break;
                const uint16_t caveIndex = readReversedUint16(&rec[0]);
                if (caveIndex >= caveFile.caves.size()) continue;
                Cave::CosmicRecord cosmic;
                cosmic.index = readReversedUint16(&rec[2]);
                cosmic.settings.maxBoulders = static_cast<uint8_t>(rec[4]);
                cosmic.settings.maxWalls = static_cast<uint8_t>(rec[5]);
                cosmic.settings.maxDiamonds = static_cast<uint8_t>(rec[6]);
                cosmic.settings.maxMonsters = static_cast<uint8_t>(rec[7]);
                cosmic.settings.monsterMask = static_cast<uint64_t>(readReversedUint32(&rec[8]))
                    | (static_cast<uint64_t>(readReversedUint32(&rec[12])) << 32);
                caveFile.caves[caveIndex].cosmics.push_back(cosmic);
            }
            continue;
        }
        if (isTrap) {
            for (uint32_t n = 0; n < count; ++n) {
                char rec[12] = {};
                if (!file.read(rec, 12)) break;
                const uint16_t caveIndex = readReversedUint16(&rec[0]);
                if (caveIndex >= caveFile.caves.size()) continue;
                Cave::TrapFullRecord trap;
                trap.index = readReversedUint16(&rec[2]);
                trap.packed = static_cast<int32_t>(readReversedUint32(&rec[4]));
                trap.look = static_cast<int32_t>(readReversedUint32(&rec[8]));
                caveFile.caves[caveIndex].trapFulls.push_back(trap);
            }
            continue;
        }
        if (isGenm) {
            const uint32_t version = readReversedUint32(verBytes);
            const int recSize = (version >= 2) ? 12 : 8;
            for (uint32_t n = 0; n < count; ++n) {
                char rec[12] = {};
                if (!file.read(rec, recSize)) break;
                const uint16_t caveIndex = readReversedUint16(&rec[0]);
                if (caveIndex >= caveFile.caves.size()) continue;
                Cave::GenomRecord genom;
                genom.index = readReversedUint16(&rec[2]);
                genom.packed = static_cast<int32_t>(readReversedUint32(&rec[4]));
                genom.behaviour = (version >= 2)
                    ? static_cast<int32_t>(readReversedUint32(&rec[8]))
                    : Cave::Entity::Genom::MOVE_WANDER;
                caveFile.caves[caveIndex].genoms.push_back(genom);
            }
            continue;
        }
        for (uint32_t n = 0; n < count; ++n) {
            char rec[8] = {};
            if (!file.read(rec, 8)) break;
            const uint16_t caveIndex = readReversedUint16(&rec[0]);
            if (caveIndex >= caveFile.caves.size()) continue;
            if (isPort) {
                Cave::PortalRecord portal;
                portal.index = readReversedUint16(&rec[2]);
                portal.packed = static_cast<int32_t>(readReversedUint32(&rec[4]));
                caveFile.caves[caveIndex].portals.push_back(portal);
            }
            else if (isQust) {
                Cave::PortalRecord quest;
                quest.index = readReversedUint16(&rec[2]);
                quest.packed = static_cast<int32_t>(readReversedUint32(&rec[4]));
                caveFile.caves[caveIndex].quests.push_back(quest);
            }
            else if (isBand) {
                Cave::PortalRecord band;
                band.index = readReversedUint16(&rec[2]);
                band.packed = static_cast<int32_t>(readReversedUint32(&rec[4]));
                caveFile.caves[caveIndex].singerBands.push_back(band);
            }
            else if (isBubl) {
                Cave::HiveBubbleRecord bubble;
                bubble.index = readReversedUint16(&rec[2]);
                bubble.packed = static_cast<int32_t>(readReversedUint32(&rec[4]));
                caveFile.caves[caveIndex].hiveBubbles.push_back(bubble);
            }
            else if (isWatr) {
                Cave::HiveBubbleRecord under;
                under.index = readReversedUint16(&rec[2]);
                under.packed = static_cast<int32_t>(readReversedUint32(&rec[4]));
                caveFile.caves[caveIndex].waterUnders.push_back(under);
            }
            else if (isElix) {
                Cave::HiveBubbleRecord under;
                under.index = readReversedUint16(&rec[2]);
                under.packed = static_cast<int32_t>(readReversedUint32(&rec[4]));
                caveFile.caves[caveIndex].elixirSurfaceUnders.push_back(under);
            }
            else if (isChum) {
                const uint16_t flags = readReversedUint16(&rec[2]);
                caveFile.caves[caveIndex].properties.unlimitedTime = (flags & 1u) != 0;
                caveFile.caves[caveIndex].properties.chumGrowthSpeed = readReversedUint32(&rec[4]);
            }
            else if (isLava) {
                caveFile.caves[caveIndex].properties.lavaGrowthSpeed = readReversedUint32(&rec[4]);
            }
            else if (isPlan) {
                caveFile.caves[caveIndex].properties.planktonGrowthMax = readReversedUint32(&rec[4]);
            }
            else if (isMoss) {
                caveFile.caves[caveIndex].properties.mossGrowthSpeed = readReversedUint32(&rec[4]);
            }
            else if (isRose) {
                caveFile.caves[caveIndex].properties.roseFrequency = readReversedUint32(&rec[4]);
            }
            else if (isGmut) {
                caveFile.caves[caveIndex].properties.genomMutations = readReversedUint32(&rec[4]);
            }
            else if (isFltr) {
                // flags (bytes 2–3): intensity 0–100; bytes 4–7: filter mode
                uint32_t inten = readReversedUint16(&rec[2]);
                const uint32_t mode = readReversedUint32(&rec[4]);
                // Legacy FLTR left flags at 0 — treat as full strength when a mode is set.
                if (inten == 0 && mode != 0) inten = 100;
                if (inten > 100) inten = 100;
                caveFile.caves[caveIndex].properties.filterIntensity = inten;
                caveFile.caves[caveIndex].properties.filterEffect = mode;
            }
        }
        if (!isPort && !isQust && !isBand && !isGenm && !isBubl && !isWatr && !isElix && !isChum && !isLava && !isPlan && !isMoss && !isRose && !isGmut && !isFltr) break;
    }

    return caveFile;
}

void Cave::File::saveToFile(const Cave::File& caveFile, const std::string& fullPath)
{
    std::ofstream file(fullPath, std::ios::binary);
    if (!file)
        throw std::runtime_error("Unable to save cave file: " + fullPath);

    // Header: 88 bytes — magic + cave count + padding
    char header[88] = {};
    header[0] = 'C'; header[1] = 'A'; header[2] = 'V'; header[3] = 'E';
    header[4] = static_cast<char>(static_cast<unsigned char>(caveFile.caves.size()));
    file.write(header, 88);

    for (const auto& cave : caveFile.caves)
    {
        // Width + height as two uint16 LE values (4 bytes total)
        char sizeBytes[4] = {};
        auto w = static_cast<uint16_t>(cave.properties.width);
        auto h = static_cast<uint16_t>(cave.properties.height);
        sizeBytes[0] = static_cast<char>(w & 0xFF);
        sizeBytes[1] = static_cast<char>((w >> 8) & 0xFF);
        sizeBytes[2] = static_cast<char>(h & 0xFF);
        sizeBytes[3] = static_cast<char>((h >> 8) & 0xFF);
        file.write(sizeBytes, 4);

        // 11 properties as uint32 LE (44 bytes), starting from plasmaGrowthSpeed
        const uint32_t* propsArray = reinterpret_cast<const uint32_t*>(&cave.properties.plasmaGrowthSpeed);
        char propsBytes[44] = {};
        for (int j = 0; j < 11; ++j)
        {
            uint32_t v = propsArray[j];
            propsBytes[j*4+0] = static_cast<char>(v & 0xFF);
            propsBytes[j*4+1] = static_cast<char>((v >> 8)  & 0xFF);
            propsBytes[j*4+2] = static_cast<char>((v >> 16) & 0xFF);
            propsBytes[j*4+3] = static_cast<char>((v >> 24) & 0xFF);
        }
        file.write(propsBytes, 44);

        // Tile data
        file.write(cave.tileData.data(), static_cast<std::streamsize>(cave.tileData.size()));
    }

    {
        uint32_t wellCount = 0;
        for (const auto& cave : caveFile.caves)
            wellCount += static_cast<uint32_t>(cave.wells.size());
        if (wellCount > 0) {
            const char wellMagic[4] = { 'W', 'E', 'L', 'L' };
            file.write(wellMagic, 4);
            writeUint32LE(file, 2); // v2: packed + spawn cap
            writeUint32LE(file, wellCount);
            for (uint16_t caveIndex = 0; caveIndex < static_cast<uint16_t>(caveFile.caves.size()); ++caveIndex) {
                for (const auto& well : caveFile.caves[caveIndex].wells) {
                    char bytes[12] = {};
                    bytes[0] = static_cast<char>(caveIndex & 0xFF);
                    bytes[1] = static_cast<char>((caveIndex >> 8) & 0xFF);
                    bytes[2] = static_cast<char>(well.index & 0xFF);
                    bytes[3] = static_cast<char>((well.index >> 8) & 0xFF);
                    const uint32_t packed = static_cast<uint32_t>(well.packed);
                    bytes[4] = static_cast<char>(packed & 0xFF);
                    bytes[5] = static_cast<char>((packed >> 8) & 0xFF);
                    bytes[6] = static_cast<char>((packed >> 16) & 0xFF);
                    bytes[7] = static_cast<char>((packed >> 24) & 0xFF);
                    const uint32_t cap = static_cast<uint32_t>(
                        Cave::Entity::Well::clampCap(well.cap));
                    bytes[8] = static_cast<char>(cap & 0xFF);
                    bytes[9] = static_cast<char>((cap >> 8) & 0xFF);
                    bytes[10] = static_cast<char>((cap >> 16) & 0xFF);
                    bytes[11] = static_cast<char>((cap >> 24) & 0xFF);
                    file.write(bytes, 12);
                }
            }
        }
    }
    const char portMagic[4] = { 'P', 'O', 'R', 'T' };
    writePackedChunk(file, portMagic, caveFile.caves, &Cave::Data::portals);
    const char qustMagic[4] = { 'Q', 'U', 'S', 'T' };
    writePackedChunk(file, qustMagic, caveFile.caves, &Cave::Data::quests);
    const char bandMagic[4] = { 'B', 'A', 'N', 'D' };
    writePackedChunk(file, bandMagic, caveFile.caves, &Cave::Data::singerBands);
    {
        uint32_t genomCount = 0;
        for (const auto& cave : caveFile.caves)
            genomCount += static_cast<uint32_t>(cave.genoms.size());
        if (genomCount > 0) {
            const char genmMagic[4] = { 'G', 'E', 'N', 'M' };
            file.write(genmMagic, 4);
            writeUint32LE(file, 2); // v2: look + movement behaviour
            writeUint32LE(file, genomCount);
            for (uint16_t caveIndex = 0; caveIndex < static_cast<uint16_t>(caveFile.caves.size()); ++caveIndex) {
                for (const auto& genom : caveFile.caves[caveIndex].genoms) {
                    char bytes[12] = {};
                    bytes[0] = static_cast<char>(caveIndex & 0xFF);
                    bytes[1] = static_cast<char>((caveIndex >> 8) & 0xFF);
                    bytes[2] = static_cast<char>(genom.index & 0xFF);
                    bytes[3] = static_cast<char>((genom.index >> 8) & 0xFF);
                    const uint32_t packed = static_cast<uint32_t>(genom.packed);
                    bytes[4] = static_cast<char>(packed & 0xFF);
                    bytes[5] = static_cast<char>((packed >> 8) & 0xFF);
                    bytes[6] = static_cast<char>((packed >> 16) & 0xFF);
                    bytes[7] = static_cast<char>((packed >> 24) & 0xFF);
                    const uint32_t behaviour = static_cast<uint32_t>(genom.behaviour);
                    bytes[8] = static_cast<char>(behaviour & 0xFF);
                    bytes[9] = static_cast<char>((behaviour >> 8) & 0xFF);
                    bytes[10] = static_cast<char>((behaviour >> 16) & 0xFF);
                    bytes[11] = static_cast<char>((behaviour >> 24) & 0xFF);
                    file.write(bytes, 12);
                }
            }
        }
    }
    const char bublMagic[4] = { 'B', 'U', 'B', 'L' };
    writePackedChunk(file, bublMagic, caveFile.caves, &Cave::Data::hiveBubbles);
    const char watrMagic[4] = { 'W', 'A', 'T', 'R' };
    writePackedChunk(file, watrMagic, caveFile.caves, &Cave::Data::waterUnders);
    const char elixMagic[4] = { 'E', 'L', 'I', 'X' };
    writePackedChunk(file, elixMagic, caveFile.caves, &Cave::Data::elixirSurfaceUnders);

    {
        uint32_t trapCount = 0;
        for (const auto& cave : caveFile.caves)
            trapCount += static_cast<uint32_t>(cave.trapFulls.size());
        if (trapCount > 0) {
            const char trapMagic[4] = { 'T', 'R', 'A', 'P' };
            file.write(trapMagic, 4);
            writeUint32LE(file, 1);
            writeUint32LE(file, trapCount);
            for (uint16_t caveIndex = 0; caveIndex < static_cast<uint16_t>(caveFile.caves.size()); ++caveIndex) {
                for (const auto& trap : caveFile.caves[caveIndex].trapFulls) {
                    char bytes[12] = {};
                    bytes[0] = static_cast<char>(caveIndex & 0xFF);
                    bytes[1] = static_cast<char>((caveIndex >> 8) & 0xFF);
                    bytes[2] = static_cast<char>(trap.index & 0xFF);
                    bytes[3] = static_cast<char>((trap.index >> 8) & 0xFF);
                    const uint32_t packed = static_cast<uint32_t>(trap.packed);
                    bytes[4] = static_cast<char>(packed & 0xFF);
                    bytes[5] = static_cast<char>((packed >> 8) & 0xFF);
                    bytes[6] = static_cast<char>((packed >> 16) & 0xFF);
                    bytes[7] = static_cast<char>((packed >> 24) & 0xFF);
                    const uint32_t look = static_cast<uint32_t>(trap.look);
                    bytes[8] = static_cast<char>(look & 0xFF);
                    bytes[9] = static_cast<char>((look >> 8) & 0xFF);
                    bytes[10] = static_cast<char>((look >> 16) & 0xFF);
                    bytes[11] = static_cast<char>((look >> 24) & 0xFF);
                    file.write(bytes, 12);
                }
            }
        }
    }

    const uint32_t chumCount = static_cast<uint32_t>(caveFile.caves.size());
    if (chumCount > 0) {
        const char chumMagic[4] = { 'C', 'H', 'U', 'M' };
        file.write(chumMagic, 4);
        writeUint32LE(file, 1);
        writeUint32LE(file, chumCount);
        for (uint16_t caveIndex = 0; caveIndex < static_cast<uint16_t>(chumCount); ++caveIndex) {
            char bytes[8] = {};
            bytes[0] = static_cast<char>(caveIndex & 0xFF);
            bytes[1] = static_cast<char>((caveIndex >> 8) & 0xFF);
            const uint16_t flags = caveFile.caves[caveIndex].properties.unlimitedTime ? 1u : 0u;
            bytes[2] = static_cast<char>(flags & 0xFF);
            bytes[3] = static_cast<char>((flags >> 8) & 0xFF);
            const uint32_t speed = caveFile.caves[caveIndex].properties.chumGrowthSpeed;
            bytes[4] = static_cast<char>(speed & 0xFF);
            bytes[5] = static_cast<char>((speed >> 8) & 0xFF);
            bytes[6] = static_cast<char>((speed >> 16) & 0xFF);
            bytes[7] = static_cast<char>((speed >> 24) & 0xFF);
            file.write(bytes, 8);
        }
    }

    if (chumCount > 0) {
        const char lavaMagic[4] = { 'L', 'A', 'V', 'A' };
        file.write(lavaMagic, 4);
        writeUint32LE(file, 1);
        writeUint32LE(file, chumCount);
        for (uint16_t caveIndex = 0; caveIndex < static_cast<uint16_t>(chumCount); ++caveIndex) {
            char bytes[8] = {};
            bytes[0] = static_cast<char>(caveIndex & 0xFF);
            bytes[1] = static_cast<char>((caveIndex >> 8) & 0xFF);
            const uint32_t speed = caveFile.caves[caveIndex].properties.lavaGrowthSpeed;
            bytes[4] = static_cast<char>(speed & 0xFF);
            bytes[5] = static_cast<char>((speed >> 8) & 0xFF);
            bytes[6] = static_cast<char>((speed >> 16) & 0xFF);
            bytes[7] = static_cast<char>((speed >> 24) & 0xFF);
            file.write(bytes, 8);
        }
    }

    uint32_t cosmCount = 0;
    for (const auto& cave : caveFile.caves)
        cosmCount += static_cast<uint32_t>(cave.cosmics.size());
    if (cosmCount > 0) {
        const char cosmMagic[4] = { 'C', 'O', 'S', 'M' };
        file.write(cosmMagic, 4);
        writeUint32LE(file, 1);
        writeUint32LE(file, cosmCount);
        for (uint16_t caveIndex = 0; caveIndex < static_cast<uint16_t>(caveFile.caves.size()); ++caveIndex) {
            for (const auto& rec : caveFile.caves[caveIndex].cosmics) {
                char bytes[16] = {};
                bytes[0] = static_cast<char>(caveIndex & 0xFF);
                bytes[1] = static_cast<char>((caveIndex >> 8) & 0xFF);
                bytes[2] = static_cast<char>(rec.index & 0xFF);
                bytes[3] = static_cast<char>((rec.index >> 8) & 0xFF);
                bytes[4] = static_cast<char>(rec.settings.maxBoulders);
                bytes[5] = static_cast<char>(rec.settings.maxWalls);
                bytes[6] = static_cast<char>(rec.settings.maxDiamonds);
                bytes[7] = static_cast<char>(rec.settings.maxMonsters);
                const uint64_t mask = rec.settings.monsterMask;
                bytes[8] = static_cast<char>(mask & 0xFF);
                bytes[9] = static_cast<char>((mask >> 8) & 0xFF);
                bytes[10] = static_cast<char>((mask >> 16) & 0xFF);
                bytes[11] = static_cast<char>((mask >> 24) & 0xFF);
                bytes[12] = static_cast<char>((mask >> 32) & 0xFF);
                bytes[13] = static_cast<char>((mask >> 40) & 0xFF);
                bytes[14] = static_cast<char>((mask >> 48) & 0xFF);
                bytes[15] = static_cast<char>((mask >> 56) & 0xFF);
                file.write(bytes, 16);
            }
        }
    }

    uint32_t nameCount = 0;
    for (const auto& cave : caveFile.caves)
        if (!cave.name.empty()) ++nameCount;
    if (nameCount > 0) {
        const char nameMagic[4] = { 'N', 'A', 'M', 'E' };
        file.write(nameMagic, 4);
        writeUint32LE(file, 1);
        writeUint32LE(file, nameCount);
        for (uint16_t caveIndex = 0; caveIndex < static_cast<uint16_t>(caveFile.caves.size()); ++caveIndex) {
            const std::string& name = caveFile.caves[caveIndex].name;
            if (name.empty()) continue;
            const uint16_t nameLen = static_cast<uint16_t>(std::min(name.size(), static_cast<size_t>(256)));
            char rec[4] = {};
            rec[0] = static_cast<char>(caveIndex & 0xFF);
            rec[1] = static_cast<char>((caveIndex >> 8) & 0xFF);
            rec[2] = static_cast<char>(nameLen & 0xFF);
            rec[3] = static_cast<char>((nameLen >> 8) & 0xFF);
            file.write(rec, 4);
            file.write(name.data(), nameLen);
        }
    }

    if (chumCount > 0) {
        const char planMagic[4] = { 'P', 'L', 'A', 'N' };
        file.write(planMagic, 4);
        writeUint32LE(file, 1);
        writeUint32LE(file, chumCount);
        for (uint16_t caveIndex = 0; caveIndex < static_cast<uint16_t>(chumCount); ++caveIndex) {
            char bytes[8] = {};
            bytes[0] = static_cast<char>(caveIndex & 0xFF);
            bytes[1] = static_cast<char>((caveIndex >> 8) & 0xFF);
            const uint32_t max = caveFile.caves[caveIndex].properties.planktonGrowthMax;
            bytes[4] = static_cast<char>(max & 0xFF);
            bytes[5] = static_cast<char>((max >> 8) & 0xFF);
            bytes[6] = static_cast<char>((max >> 16) & 0xFF);
            bytes[7] = static_cast<char>((max >> 24) & 0xFF);
            file.write(bytes, 8);
        }
    }

    if (chumCount > 0) {
        const char mossMagic[4] = { 'M', 'O', 'S', 'S' };
        file.write(mossMagic, 4);
        writeUint32LE(file, 1);
        writeUint32LE(file, chumCount);
        for (uint16_t caveIndex = 0; caveIndex < static_cast<uint16_t>(chumCount); ++caveIndex) {
            char bytes[8] = {};
            bytes[0] = static_cast<char>(caveIndex & 0xFF);
            bytes[1] = static_cast<char>((caveIndex >> 8) & 0xFF);
            const uint32_t speed = caveFile.caves[caveIndex].properties.mossGrowthSpeed;
            bytes[4] = static_cast<char>(speed & 0xFF);
            bytes[5] = static_cast<char>((speed >> 8) & 0xFF);
            bytes[6] = static_cast<char>((speed >> 16) & 0xFF);
            bytes[7] = static_cast<char>((speed >> 24) & 0xFF);
            file.write(bytes, 8);
        }
    }

    if (chumCount > 0) {
        const char roseMagic[4] = { 'R', 'O', 'S', 'E' };
        file.write(roseMagic, 4);
        writeUint32LE(file, 1);
        writeUint32LE(file, chumCount);
        for (uint16_t caveIndex = 0; caveIndex < static_cast<uint16_t>(chumCount); ++caveIndex) {
            char bytes[8] = {};
            bytes[0] = static_cast<char>(caveIndex & 0xFF);
            bytes[1] = static_cast<char>((caveIndex >> 8) & 0xFF);
            const uint32_t freq = caveFile.caves[caveIndex].properties.roseFrequency;
            bytes[4] = static_cast<char>(freq & 0xFF);
            bytes[5] = static_cast<char>((freq >> 8) & 0xFF);
            bytes[6] = static_cast<char>((freq >> 16) & 0xFF);
            bytes[7] = static_cast<char>((freq >> 24) & 0xFF);
            file.write(bytes, 8);
        }
    }

    if (chumCount > 0) {
        const char gmutMagic[4] = { 'G', 'M', 'U', 'T' };
        file.write(gmutMagic, 4);
        writeUint32LE(file, 1);
        writeUint32LE(file, chumCount);
        for (uint16_t caveIndex = 0; caveIndex < static_cast<uint16_t>(chumCount); ++caveIndex) {
            char bytes[8] = {};
            bytes[0] = static_cast<char>(caveIndex & 0xFF);
            bytes[1] = static_cast<char>((caveIndex >> 8) & 0xFF);
            const uint32_t chance = caveFile.caves[caveIndex].properties.genomMutations;
            bytes[4] = static_cast<char>(chance & 0xFF);
            bytes[5] = static_cast<char>((chance >> 8) & 0xFF);
            bytes[6] = static_cast<char>((chance >> 16) & 0xFF);
            bytes[7] = static_cast<char>((chance >> 24) & 0xFF);
            file.write(bytes, 8);
        }
    }

    if (chumCount > 0) {
        const char fltrMagic[4] = { 'F', 'L', 'T', 'R' };
        file.write(fltrMagic, 4);
        writeUint32LE(file, 1);
        writeUint32LE(file, chumCount);
        for (uint16_t caveIndex = 0; caveIndex < static_cast<uint16_t>(chumCount); ++caveIndex) {
            char bytes[8] = {};
            bytes[0] = static_cast<char>(caveIndex & 0xFF);
            bytes[1] = static_cast<char>((caveIndex >> 8) & 0xFF);
            const uint16_t inten = static_cast<uint16_t>(
                caveFile.caves[caveIndex].properties.filterIntensity);
            bytes[2] = static_cast<char>(inten & 0xFF);
            bytes[3] = static_cast<char>((inten >> 8) & 0xFF);
            const uint32_t filter = caveFile.caves[caveIndex].properties.filterEffect;
            bytes[4] = static_cast<char>(filter & 0xFF);
            bytes[5] = static_cast<char>((filter >> 8) & 0xFF);
            bytes[6] = static_cast<char>((filter >> 16) & 0xFF);
            bytes[7] = static_cast<char>((filter >> 24) & 0xFF);
            file.write(bytes, 8);
        }
    }
}