#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Molder
     * @brief Jelly-like wanderer. Souls in an 11x11 around it pathfind toward it;
     * an adjacent Soul is converted into a SoulBullet (with the Funnel soul-suck
     * ripple) that then chases Jim.
     */
    class Molder : public Base {
    public:
        static constexpr int FRAME_BASE = 2384;
        static constexpr int FRAME_COUNT = 8;
        /// @brief Hold time after arriving (~0.2s at 8 game ticks/sec), same as Jelly.
        static constexpr int HOLD_TICKS = 2;
        /// @brief Chebyshev radius for the 11x11 Soul attract zone (5 + self + 5).
        static constexpr int ATTRACT_RADIUS = 5;

        Molder()
            : Base(Type::Molder, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            direction = Cave::Entity::getRandomDirection();
        }

        static bool isMolderTexture(int tex) {
            return tex >= FRAME_BASE && tex < FRAME_BASE + FRAME_COUNT;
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
