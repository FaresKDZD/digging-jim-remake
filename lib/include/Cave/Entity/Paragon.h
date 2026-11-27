#pragma once
#include "Cave/Entity/Base.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Paragon
     * @brief Floating diamond lookalike with hyper-neon elixir waves (stronger
     * than crazed Funnel). Collectible like a Diamond but does not fall.
     */
    class Paragon : public Base {
    public:
        /// @brief Same sprite strip as Diamond.
        static constexpr int FRAME_BASE = 16;
        static constexpr int FRAME_COUNT = 8;

        Paragon()
            : Base(Type::Paragon, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Collectable);
            addTrait(Trait::Slippery);
            addTrait(Trait::Traversable);
        }

    private:
        static std::vector<int> getFrames() {
            std::vector<int> frames;
            frames.reserve(static_cast<size_t>(FRAME_COUNT));
            for (int i = 0; i < FRAME_COUNT; ++i)
                frames.push_back(FRAME_BASE + i);
            return frames;
        }
    };
}
