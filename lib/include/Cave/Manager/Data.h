#pragma once

#include "Cave/Properties/Properties.h"
#include "Cave/Entity/Entity.h"
#include <cstdint>
#include <string>
#include <vector>

namespace Cave {

    /// @brief Per-well spawn settings stored alongside cave tile data.
    /// WELL chunk v1 stored only `packed`; v2 adds `cap` (max alive from this well).
    struct WellRecord {
        uint16_t index = 0;
        int32_t packed = 0;
        int32_t cap = Entity::Well::CAP_DEFAULT;
    };

    /// @brief Per-portal id/link stored alongside cave tile data.
    struct PortalRecord {
        uint16_t index = 0;
        int32_t packed = 0;
    };

    /// @brief Per-Genom layer/hue look + movement behaviour alongside cave tile data.
    /// GENM v1 stored only `packed`; v2 adds `behaviour` (movement mode).
    struct GenomRecord {
        uint16_t index = 0;
        int32_t packed = 0;
        int32_t behaviour = 0; ///< Cave::Entity::Genom movement mode (MOVE_*).
    };

    /// @brief Cell index of a hive-hunter-bubbled monster (packed unused, WELL-style chunk).
    struct HiveBubbleRecord {
        uint16_t index = 0;
        int32_t packed = 0;
    };

    /// @brief Full trap contents: contained monster type + Genom/Fish look.
    struct TrapFullRecord {
        uint16_t index = 0;
        /// @brief Low 16 bits = contained Type; bits 16-23 = fish facing Direction.
        int32_t packed = 0;
        int32_t look = 0;   ///< Genom/Fish look (LOOK_VALID bit when set).
    };

    /// @brief Per-singularity cosmic job limits stored alongside cave tile data.
    struct CosmicRecord {
        uint16_t index = 0;
        Entity::Cosmic::Settings settings{};
    };

    /**
     * @brief Represents a single cave's data.
     *
     * This struct stores the cave properties and the associated tile data.
     */
    struct Data {
        /**
         * @brief Properties of the cave.
         */
        Cave::Properties properties;

        /**
         * @brief Raw tile data for the cave.
         *
         * Each element corresponds to a tile in the cave grid.
         */
        std::vector<char> tileData;

        /**
         * @brief Spawn settings for each Well in this cave.
         */
        std::vector<WellRecord> wells;

        /**
         * @brief Id and link settings for each Portal in this cave.
         */
        std::vector<PortalRecord> portals;

        /// @brief Per-Questo quest. packed = kind | (monster << 8) | (count << 24).
        std::vector<PortalRecord> quests;

        /// @brief Band number for Singer, Singer Door, and Singer Block. packed = band.
        std::vector<PortalRecord> singerBands;

        /// @brief Sticky layer/hue look for each Genom / GenomEgg / Fish / Pet in this cave.
        std::vector<GenomRecord> genoms;

        /// @brief Monsters left in a hive hunter bubble (editor / save).
        std::vector<HiveBubbleRecord> hiveBubbles;

        /// @brief Cells with water covered under another entity (editor / save / sim-keep).
        std::vector<HiveBubbleRecord> waterUnders;

        /// @brief Cells with surface elixir covered under another entity (editor / save / sim-keep).
        std::vector<HiveBubbleRecord> elixirSurfaceUnders;

        /// @brief Full traps and their contained monster + look (editor / save / sim-keep).
        std::vector<TrapFullRecord> trapFulls;

        /// @brief Job limits for each Singularity in this cave.
        std::vector<CosmicRecord> cosmics;

        /// @brief Optional display name (not in the classic .cav properties blob). Persisted via NAME chunk.
        std::string name;

        /**
         * @brief Get the corresponding entity from the tile data char.
         */
        static Cave::Entity::Base getTileEntity(const char& tile);

        /**
         * @brief Map an entity type back to a raw tile id for save/export.
         * Transient / player types (Jim, explosions, etc.) become Space.
         */
        static unsigned char getTileId(Cave::Entity::Type type);

        /**
         * @brief Whether the tile is the start door.
         */
        static bool isStartDoor(const char& tile);
    };
}
