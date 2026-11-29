#pragma once
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Funnel.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Paragon
     * @brief Floating diamond lookalike with hyper-neon elixir waves on land
     * (stronger than crazed Funnel). In water those neon waves are replaced by
     * a subtler center-tile distortion. Collectible like a Diamond but does not fall.
     */
    class Paragon : public Base {
    public:
        /// @brief Same sprite strip as Diamond.
        static constexpr int FRAME_BASE = 16;
        static constexpr int FRAME_COUNT = 8;
        /// @brief Looping center-wave period while waterlogged (slow expanding ripples).
        static constexpr int WATER_WAVE_FRAMES = 26;
        /// @brief zohal_boulder_wave mode 2 = soft expand (weaker than Soul suck).
        static constexpr int WATER_WAVE_MODE = 2;
        /// @brief Wet-wave origin Y offset from the top of the 32px tile.
        static constexpr float WATER_WAVE_CENTER_FROM_TOP = 10.f;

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
