#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>
#include "Cave/Entity/Cosmic.h"

static constexpr uint32_t QUOTA_MIN = 0u;
static constexpr uint32_t QUOTA_MAX = 999u;
static constexpr uint32_t DIAMOND_VALUE_MIN = 0u;
static constexpr uint32_t DIAMOND_VALUE_MAX = 99u;
static constexpr uint32_t EXTRA_DIAMOND_VALUE_MIN = 0u;
static constexpr uint32_t EXTRA_DIAMOND_VALUE_MAX = 99u;
static constexpr uint32_t AMOEBA_GRWOTH_MAX_MIN = 0u;
static constexpr uint32_t AMOEBA_GRWOTH_MAX_MAX = 9999u;
static constexpr uint32_t PLANKTON_GROWTH_MAX_MIN = 0u;
static constexpr uint32_t PLANKTON_GROWTH_MAX_MAX = 9999u;
static constexpr uint32_t ROSE_FREQUENCY_MIN = 0u;
static constexpr uint32_t ROSE_FREQUENCY_MAX = 1000u;
static constexpr uint32_t GENOM_MUTATIONS_MIN = 0u;
static constexpr uint32_t GENOM_MUTATIONS_MAX = 1000u;
static constexpr uint32_t TIME_MIN = 0u;
static constexpr uint32_t TIME_MAX = 999u;
static constexpr uint32_t MAGIC_WALL_TIME_MIN = 0u;
static constexpr uint32_t MAGIC_WALL_TIME_MAX = 999u;
static constexpr uint32_t AMOEBA_GROWTH_SPEED_MIN = 0u;
static constexpr uint32_t AMOEBA_GROWTH_SPEED_MAX = 1000u;
static constexpr uint32_t PLASMA_GROWTH_SPEED_MIN = 0u;
static constexpr uint32_t PLASMA_GROWTH_SPEED_MAX = 1000u;
static constexpr uint32_t CHUM_GROWTH_SPEED_MIN = 0u;
static constexpr uint32_t CHUM_GROWTH_SPEED_MAX = 1000u;
static constexpr uint32_t LAVA_GROWTH_SPEED_MIN = 0u;
static constexpr uint32_t LAVA_GROWTH_SPEED_MAX = 1000u;
static constexpr uint32_t MOSS_GROWTH_SPEED_MIN = 0u;
static constexpr uint32_t MOSS_GROWTH_SPEED_MAX = 1000u;
static constexpr uint32_t HUE_MIN = 0u;
static constexpr uint32_t HUE_MAX = 200u;
static constexpr uint32_t SAT_MIN = 0u;
static constexpr uint32_t SAT_MAX = 200u;
static constexpr uint32_t LUM_MIN = 0u;
static constexpr uint32_t LUM_MAX = 200u;
static constexpr uint32_t FILTER_INTENSITY_MIN = 0u;
static constexpr uint32_t FILTER_INTENSITY_MAX = 100u;

static constexpr ImGuiInputTextFlags INPUT_FLAGS = ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_ParseEmptyRefVal;

namespace Cave {

    /// @brief Anchor point used when resizing a cave — determines where existing content is pinned.
    enum class ResizeAnchor {
        NW, N, NE,
        W,  C,  E,
        SW, S,  SE
    };

    /// @brief Full-screen post filter for a cave (one at a time). Persisted via FLTR chunk.
    enum class FilterEffect : uint32_t {
        None = 0,
        ChromaticAberration = 1,
        CrtScanlines = 2,
        InvertedColors = 3,
        VhsGlitches = 4,
        Pixelation = 5,
        Posterization = 6,
        Emboss = 7,
        Sobel = 8,
        Kuwahara = 9,
    };

    /// Pixelation block sizes: 1 (32× native), 2 (16×), 4 (8×), 8 (4×), 16 (2×), 32 (1×), 64, 128…
    inline constexpr uint32_t PIXELATION_BLOCK_STEPS[] = { 1u, 2u, 4u, 8u, 16u, 32u, 64u, 128u };
    inline constexpr int PIXELATION_BLOCK_STEP_COUNT =
        static_cast<int>(sizeof(PIXELATION_BLOCK_STEPS) / sizeof(PIXELATION_BLOCK_STEPS[0]));

    inline int pixelationStepIndex(uint32_t intensity01to100) {
        const double t = static_cast<double>(std::clamp(intensity01to100, 0u, 100u)) / 100.0;
        return std::clamp(
            static_cast<int>(std::lround(t * (PIXELATION_BLOCK_STEP_COUNT - 1))),
            0, PIXELATION_BLOCK_STEP_COUNT - 1);
    }

    /// Mosaic cell size in texture pixels for the given intensity.
    inline uint32_t pixelationBlockSize(uint32_t intensity01to100) {
        return PIXELATION_BLOCK_STEPS[pixelationStepIndex(intensity01to100)];
    }

    /// Snap intensity onto the nearest power-of-two pixelation step.
    inline uint32_t snapIntensityForPixelation(uint32_t intensity01to100) {
        const int idx = pixelationStepIndex(intensity01to100);
        return static_cast<uint32_t>(std::clamp(
            static_cast<int>(std::lround(
                static_cast<double>(idx) * 100.0 / (PIXELATION_BLOCK_STEP_COUNT - 1))),
            0, 100));
    }

    /**
     * @struct Properties
     * @brief Represents the properties of a cave.
     *
     * The order of these properties matches how they appear in a .cav file.
     */
    struct Properties {
        uint32_t width;
        uint32_t height;
        uint32_t plasmaGrowthSpeed;
        uint32_t time;
        uint32_t quota;
        uint32_t diamondValue;
        uint32_t extraDiamondValue;
        uint32_t amoebaGrowthSpeed;
        uint32_t amoebaGrowthMax;
        uint32_t magicWallTime;
        uint32_t hue;
        uint32_t sat;
        uint32_t lum;
        /// @brief Extra field (not in the 11×uint32 .cav properties blob). Persisted via CHUM chunk.
        uint32_t chumGrowthSpeed = 0;
        /// @brief Extra field (not in the 11×uint32 .cav properties blob). CHUM flags bit 0.
        bool unlimitedTime = false;
        /// @brief Extra field (not in the 11×uint32 .cav properties blob). Persisted via LAVA chunk.
        uint32_t lavaGrowthSpeed = 0;
        /// @brief Extra field (not in the 11×uint32 .cav properties blob). Persisted via PLAN chunk.
        /// 0 means unlimited plankton splitting.
        uint32_t planktonGrowthMax = 0;
        /// @brief Extra field (not in the 11×uint32 .cav properties blob). Persisted via MOSS chunk.
        uint32_t mossGrowthSpeed = 0;
        /// @brief Chance per 1000 that a new Moss tile is rose-capable. Default 10 (~1%). Persisted via ROSE chunk.
        uint32_t roseFrequency = 10;
        /// @brief Chance per 1000 that a Genom offspring mutates. Default 50 (~5% / 1-in-20). Persisted via GMUT chunk.
        uint32_t genomMutations = 50;
        /// @brief Full-screen post filter. Persisted via FLTR chunk. Default none.
        uint32_t filterEffect = static_cast<uint32_t>(FilterEffect::None);
        /// @brief Filter strength 0–100 for effects that support it. Persisted in FLTR flags. Default 100.
        uint32_t filterIntensity = 100;
    };

    /**
     * @brief Opens an ImGui editor window for modifying cave properties.
     *
     * @details
     * This function displays an interactive ImGui window that allows editing
     * of cave properties such as diamond quota, scoring values, amoeba growth
     * parameters, time limits, plasma growth speed, and cave colors.
     *
     * @param window The SFML render window hosting ImGui.
     * @param props Reference to the current cave properties (modified in-place).
     * @param original Backup of the original cave properties, used for reset.
     * @param diamondCount The current number of diamonds in the cave (used by "Count" button).
     * @param trigger Reference to a flag set to true if the user clicks "OK".
     */
    void editCaveProperties(sf::RenderWindow& window, Cave::Properties& props, Cave::Properties original, const int& diamondCount, bool& trigger, bool developerMode = false, std::function<void()> onTest = nullptr, bool* editableBorders = nullptr);

    /// @brief Opens a Cosmic Settings dialog for a placed Singularity.
    void editCosmicSettings(sf::RenderWindow& window, Cave::Entity::Cosmic::Settings& settings, Cave::Entity::Cosmic::Settings original, bool& trigger);
}


