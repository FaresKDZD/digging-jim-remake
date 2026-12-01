#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Sleeper
     * @brief Sleeps as a pushable boulder (soft-lands on monsters, crushes Jim) until
     * Jim stirs it in an 11x11 area (5 tiles of continuous movement per wake stage).
     * Fully awake it chases Jim; leaves range / inaccessible for 5s / contact ?
     * sleep anim reverse.
     *
     * spawnCredit = mode, extra = sleep-strip frame / wake stage (0..3),
     * stuckTicks = tiles toward next wake stage, dutyTicks = stop / inaccessible timer.
     */
    class Sleeper : public Base {
    public:
        static constexpr int SLEEP_BASE = 2272;
        static constexpr int SLEEP_COUNT = 4;
        static constexpr int AWAKE_BASE = 2276;
        static constexpr int AWAKE_COUNT = 8;

        /// @brief Chebyshev radius for the detect box (center ±5 ? 11x11).
        static constexpr int DETECT_RADIUS = 5;
        /// @brief Continuous Jim tile-steps needed to advance one wake stage.
        static constexpr int WAKE_TILES = 5;
        /// @brief Game ticks per second (TickCounter: 8 frames per tick @ ~64 fps).
        static constexpr int TICKS_PER_SEC = 8;
        static constexpr int STOP_TICKS_STAGE1 = TICKS_PER_SEC * 1;
        static constexpr int STOP_TICKS_STAGE2 = TICKS_PER_SEC * 2;
        static constexpr int INACCESSIBLE_TICKS = TICKS_PER_SEC * 5;

        static constexpr int MODE_SLEEPING = 0;
        static constexpr int MODE_RISING = 1;   // brief hold on sleep frame 3
        static constexpr int MODE_AWAKE = 2;
        static constexpr int MODE_TO_SLEEP = 3; // sleep strip backwards into bed
        static constexpr int MODE_REGRESS = 4;  // sleep strip backwards from wake stage

        Sleeper()
            : Base(Type::Sleeper, Animation{ sleepFrames(), 0 }) {
            addTrait(Trait::Crushable);
            addTrait(Trait::Pushable);
            addTrait(Trait::Slippery);
            direction = Cave::Entity::getRandomDirection();
            spawnCredit = MODE_SLEEPING;
            extra = 0;
            stuckTicks = 0;
            dutyTicks = 0;
        }

        static int mode(const Base& ent) { return ent.spawnCredit; }
        static void setMode(Base& ent, int m) { ent.spawnCredit = m; }

        static int sleepFrame(const Base& ent) { return ent.extra; }
        static void setSleepFrame(Base& ent, int frame) {
            if (frame < 0) frame = 0;
            if (frame >= SLEEP_COUNT) frame = SLEEP_COUNT - 1;
            ent.extra = frame;
        }

        static bool isSleepPhase(const Base& ent) {
            if (ent.getType() != Type::Sleeper) return false;
            const int m = ent.spawnCredit;
            return m == MODE_SLEEPING || m == MODE_RISING
                || m == MODE_TO_SLEEP || m == MODE_REGRESS;
        }

        static bool isAwake(const Base& ent) {
            return ent.getType() == Type::Sleeper && ent.spawnCredit == MODE_AWAKE;
        }

        static Animation awakeAnimation() {
            return Animation{ awakeFrames(), Utils::randomInteger(0, AWAKE_COUNT - 1) };
        }

        static Animation sleepAnimation(int startFrame = 0) {
            return Animation{ sleepFrames(), startFrame };
        }

        static std::vector<int> sleepFrames() {
            std::vector<int> frames;
            frames.reserve(SLEEP_COUNT);
            for (int i = 0; i < SLEEP_COUNT; ++i)
                frames.push_back(SLEEP_BASE + i);
            return frames;
        }

        static std::vector<int> awakeFrames() {
            std::vector<int> frames;
            frames.reserve(AWAKE_COUNT);
            for (int i = 0; i < AWAKE_COUNT; ++i)
                frames.push_back(AWAKE_BASE + i);
            return frames;
        }
    };
}
