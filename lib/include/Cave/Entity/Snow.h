#pragma once
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Type.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Snow
     * @brief Diggable ground like dirt. Frames in snow.png are random variants,
     * not an animation loop.
     */
    class Snow : public Base {
    public:
        static constexpr int FRAME_BASE = 2244;
        static constexpr int FRAME_COUNT = 16;

        Snow()
            : Base(Type::Snow, Utils::randomInteger(FRAME_BASE, FRAME_BASE + FRAME_COUNT - 1)) {
            addTrait(Trait::Static);
            addTrait(Trait::Free);
            addTrait(Trait::Traversable);
        }
    };
}
