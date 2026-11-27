#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Cave/Entity/Jim.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class SnowStorm
     * @brief Jelly-style empty wanderer. After ~5s of roaming it stands still and
     * emits a 9×9 freeze field for ~5s, then resumes wandering. Immune to freeze.
     *
     * spawnCredit = mode, dutyTicks = wander/storm countdown.
     * extra / targetIndex are owned by wanderTowardRandomEmpty while roaming.
     */
    class SnowStorm : public Base {
    public:
        static constexpr int FRAME_BASE = 2284;
        static constexpr int FRAME_COUNT = 8;

        /// @brief Chebyshev radius for the freeze burst (center ±4 ? 9×9).
        static constexpr int STORM_RADIUS = 4;
        /// @brief Game ticks per second (TickCounter: 8 frames/tick @ ~64 fps).
        static constexpr int TICKS_PER_SEC = 8;
        static constexpr int WANDER_TICKS = TICKS_PER_SEC * 5;
        /// @brief Frames per Chebyshev ring for the in?out appear / clear wave.
        static constexpr int WAVE_FRAMES_PER_RING = Jim::FREEZE_COLD_FPS / 8; // ~0.125s
        static constexpr int STORM_EXPAND_FRAMES =
            (STORM_RADIUS + 1) * WAVE_FRAMES_PER_RING;
        static constexpr int STORM_SHRINK_FRAMES = STORM_EXPAND_FRAMES;
        /// @brief Full frost lifetime (~5s): expand + hold + shrink.
        static constexpr int STORM_ZONE_FRAMES = Jim::FREEZE_COLD_FPS * 5;
        static constexpr int STORM_HOLD_FRAMES =
            STORM_ZONE_FRAMES - STORM_EXPAND_FRAMES - STORM_SHRINK_FRAMES;
        /// @brief Stand still for the whole freeze wave (ticks = frames / 8).
        static constexpr int STORM_TICKS = STORM_ZONE_FRAMES / 8;

        static constexpr int MODE_WANDER = 0;
        static constexpr int MODE_STORM = 1;

        SnowStorm()
            : Base(Type::SnowStorm, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            direction = Cave::Entity::getRandomDirection();
            spawnCredit = MODE_WANDER;
            dutyTicks = 0;
            extra = 0;
            targetIndex = -1;
        }

        static int mode(const Base& ent) { return ent.spawnCredit; }
        static void setMode(Base& ent, int m) { ent.spawnCredit = m; }

        static Animation idleAnimation() {
            return Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) };
        }

        static std::vector<int> getFrames() {
            std::vector<int> frames;
            frames.reserve(FRAME_COUNT);
            for (int i = 0; i < FRAME_COUNT; ++i)
                frames.push_back(FRAME_BASE + i);
            return frames;
        }
    };
}
