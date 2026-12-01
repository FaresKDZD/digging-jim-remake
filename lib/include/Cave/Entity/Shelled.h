#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Shelled
     * @brief Shielded Protozo-like walker. Cycles active (5s) ? sleep-in ? sleep
     * (5s, fallable/pushable/slippery; soft-lands on monsters, crushes Jim) ? sleep-out.
     * Crush/explosion while shielded strips the shell (bare); bare stays permanently
     * active with no sleep cycle.
     *
     * spawnCredit = mode, extra = phase timer ticks.
     */
    class Shelled : public Base {
    public:
        static constexpr int FRAME_BASE = 2224;
        static constexpr int FRAME_COUNT = 8;
        static constexpr int SLEEP_BASE = 2232;
        static constexpr int SLEEP_COUNT = 4;
        static constexpr int BARE_BASE = 2236;
        static constexpr int BARE_COUNT = 8;

        static constexpr int ACTIVE_TICKS = 8 * 5;
        static constexpr int SLEEP_TICKS = 8 * 5;

        static constexpr int MODE_ACTIVE = 0;
        static constexpr int MODE_TO_SLEEP = 1;
        static constexpr int MODE_SLEEP = 2;
        static constexpr int MODE_FROM_SLEEP = 3;
        static constexpr int MODE_BARE = 4;

        Shelled()
            : Base(Type::Shelled, Animation{ activeFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            direction = Cave::Entity::getRandomDirection();
            spawnCredit = MODE_ACTIVE;
            extra = 0;
        }

        /// @brief Placeable/persisted bare form (tile 164). No sleep cycle.
        static Shelled bare() {
            Shelled s;
            setMode(s, MODE_BARE);
            s.extra = 0;
            s.setAnimation(bareAnimation());
            return s;
        }

        static int mode(const Base& ent) { return ent.spawnCredit; }
        static void setMode(Base& ent, int m) { ent.spawnCredit = m; }

        static bool isBare(const Base& ent) {
            return ent.getType() == Type::Shelled && ent.spawnCredit == MODE_BARE;
        }

        static bool isShielded(const Base& ent) {
            return ent.getType() == Type::Shelled && ent.spawnCredit != MODE_BARE;
        }

        static bool isSleeping(const Base& ent) {
            return ent.getType() == Type::Shelled && ent.spawnCredit == MODE_SLEEP;
        }

        /// @brief Sleep-in, asleep, or sleep-out ? fallable; soft-land except on Jim.
        static bool isSleepPhase(const Base& ent) {
            if (ent.getType() != Type::Shelled) return false;
            const int m = ent.spawnCredit;
            return m == MODE_TO_SLEEP || m == MODE_SLEEP || m == MODE_FROM_SLEEP;
        }

        static Animation activeAnimation() {
            return Animation{ activeFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) };
        }

        static Animation bareAnimation() {
            return Animation{ bareFrames(), Utils::randomInteger(0, BARE_COUNT - 1) };
        }

        static Animation sleepAnimation(int startFrame = 0) {
            return Animation{ sleepFrames(), startFrame };
        }

        static std::vector<int> activeFrames() {
            std::vector<int> frames;
            frames.reserve(FRAME_COUNT);
            for (int i = 0; i < FRAME_COUNT; ++i)
                frames.push_back(FRAME_BASE + i);
            return frames;
        }

        static std::vector<int> sleepFrames() {
            std::vector<int> frames;
            frames.reserve(SLEEP_COUNT);
            for (int i = 0; i < SLEEP_COUNT; ++i)
                frames.push_back(SLEEP_BASE + i);
            return frames;
        }

        static std::vector<int> bareFrames() {
            std::vector<int> frames;
            frames.reserve(BARE_COUNT);
            for (int i = 0; i < BARE_COUNT; ++i)
                frames.push_back(BARE_BASE + i);
            return frames;
        }
    };
}
