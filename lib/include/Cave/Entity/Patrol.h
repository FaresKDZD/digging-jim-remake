#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Patrol
     * @brief Horizontal walker. Right plays the sheet forward; left plays it in reverse.
     * Turns only when blocked. Falls through holes, holding the 7th frame while airborne.
     */
    class Patrol : public Base {
    public:
        static constexpr int FRAME_BASE = 2172;
        static constexpr int FRAME_COUNT = 8;
        /// @brief Half walk speed (same as Caterpillar).
        static constexpr int SLIDE_INC = 2;
        /// @brief 7th frame (1-based) held while falling — index 6.
        static constexpr int FALL_HOLD_FRAME = 6;

        Patrol()
            : Base(Type::Patrol, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            direction = Utils::randomInteger(0, 1) == 0 ? Direction::LEFT : Direction::RIGHT;
            setAnimationReverse(direction == Direction::LEFT);
        }

        static Animation walkAnimation(Direction dir) {
            Animation anim{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) };
            anim.reverse = (dir == Direction::LEFT);
            return anim;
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
