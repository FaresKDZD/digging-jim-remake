#pragma once
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Type.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Nebula
     * @brief Diggable ground like dirt/snow. Random purple-grain variants; a
     * continuous yellow/magenta/cyan wave filter is applied in Game post-FX.
     */
    class Nebula : public Base {
    public:
        static constexpr int FRAME_BASE = 2292;
        static constexpr int FRAME_COUNT = 8;

        Nebula()
            : Base(Type::Nebula, Utils::randomInteger(FRAME_BASE, FRAME_BASE + FRAME_COUNT - 1)) {
            addTrait(Trait::Static);
            addTrait(Trait::Free);
            addTrait(Trait::Traversable);
        }
    };
}
