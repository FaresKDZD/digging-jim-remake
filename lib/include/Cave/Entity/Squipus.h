#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Squipus
     * @brief Water-bound wanderer (Jelly-style). Hunts Jim only while Jim shares
     * the same contiguous water body. Out of water it falls like a Fish.
     *
     * targetIndex = wander goal, extra = hold ticks after arriving.
     */
    class Squipus : public Base {
    public:
        static constexpr int FRAME_BASE = 2156;
        static constexpr int FRAME_COUNT = 8;
        /// @brief Hold time after arriving (~0.2s at 8 game ticks/sec).
        static constexpr int HOLD_TICKS = 2;

        Squipus()
            : Base(Type::Squipus, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            addTrait(Trait::Slippery);
            direction = Cave::Entity::getRandomDirection();
            targetIndex = -1;
            extra = 0;
        }

        static Animation idleAnimation() {
            return Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) };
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
