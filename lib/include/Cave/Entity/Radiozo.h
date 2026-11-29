#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Radiozo
     * @brief Left-wall follower that keeps 3x3/corner contact. With no nearby wall
     * it pathfinds to the nearest solid, then latches facing so travel runs:
     * wall-right -> down, wall-down -> left, wall-left -> up, wall-up -> right.
     * Dead ends use Protozo-style moving-gated turnaround (no hold timer).
     * spawnCredit = MODE_SEEK / MODE_FOLLOW.
     */
    class Radiozo : public Base {
    public:
        static constexpr int FRAME_BASE = 2400;
        static constexpr int FRAME_COUNT = 8;

        static constexpr int MODE_SEEK = 0;
        static constexpr int MODE_FOLLOW = 1;

        Radiozo()
            : Base(Type::Radiozo, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            direction = Cave::Entity::getRandomDirection();
            spawnCredit = MODE_SEEK;
        }

        static int mode(const Base& ent) { return ent.spawnCredit; }
        static void setMode(Base& ent, int m) { ent.spawnCredit = m; }

        static bool isRadiozoTexture(int tex) {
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
