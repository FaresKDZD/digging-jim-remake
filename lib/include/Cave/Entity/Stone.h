#pragma once
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Type.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Stone
     * @brief Solid brick-like wall. Immutable + Slippery like Wall, but water-loggable.
     * Frames in stone.png are random variants, not an animation loop.
     * Shares the Sand palette slot with Sand.
     */
    class Stone : public Base {
    public:
        static constexpr int FRAME_BASE = 2452;
        static constexpr int FRAME_COUNT = 8;

        Stone()
            : Base(Type::Stone, Utils::randomInteger(FRAME_BASE, FRAME_BASE + FRAME_COUNT - 1)) {
            addTrait(Trait::Immutable);
            addTrait(Trait::Slippery);
        }

        static bool isStoneTexture(int tex) {
            return tex >= FRAME_BASE && tex < FRAME_BASE + FRAME_COUNT;
        }
    };
}
