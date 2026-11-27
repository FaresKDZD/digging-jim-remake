#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Zohal
     * @brief Pathfinds toward a perch at least MIN_ABOVE tiles above Jim
     * (same column), then lays Boulders downward like a Genom egg drop. The
     * boulder slides out from inside Zohal and is drawn under it. Does not
     * chase Jim. Lays from any height >= MIN_ABOVE while above Jim.
     *
     * targetIndex / extra = wander goal + hold. dutyTicks = lay cooldown.
     */
    class Zohal : public Base {
    public:
        static constexpr int FRAME_BASE = 2365;
        static constexpr int FRAME_COUNT = 8;
        /// @brief Hold time after arriving (~0.2s at 8 game ticks/sec), same as Jelly.
        static constexpr int HOLD_TICKS = 2;
        /// @brief Ticks between boulder lays (~1s at 8 game ticks/sec).
        static constexpr int LAY_COOLDOWN = 8;
        /// @brief Minimum vertical gap above Jim before laying.
        static constexpr int MIN_ABOVE = 3;

        Zohal()
            : Base(Type::Zohal, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            direction = Cave::Entity::getRandomDirection();
            dutyTicks = 0;
        }

    private:
        static std::vector<int> getFrames() {
            std::vector<int> frames;
            frames.reserve(FRAME_COUNT);
            for (int i = 0; i < FRAME_COUNT; ++i)
                frames.push_back(FRAME_BASE + i);
            return frames;
        }
    };
}
