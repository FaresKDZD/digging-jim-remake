#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Hydran
     * @brief Protozo-style left-hand walker that only swims through water.
     * Dry cells are not entered. Out of water it falls (no monster crush) and is
     * Slippery so fallables slide off it.
     */
    class Hydran : public Base {
    public:
        static constexpr int FRAME_BASE = 2420;
        static constexpr int FRAME_COUNT = 8;

        Hydran()
            : Base(Type::Hydran, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            // Slippery while dry (cleared in water by updateHydran).
            addTrait(Trait::Slippery);
            direction = Cave::Entity::getRandomDirection();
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
