#pragma once
#include <algorithm>
#include "Cave/Entity/Base.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Buildit
     * @brief Placeable inventory tile. Survives explosions, does not fall or push.
     * Collectable only via space-click (not by walking into). Eight visual variants
     * from buildit.png.
     */
    class Buildit : public Base {
    public:
        static constexpr int FRAME_BASE = 2164;
        static constexpr int FRAME_COUNT = 8;

        Buildit()
            : Buildit(Utils::randomInteger(0, FRAME_COUNT - 1)) {}

        explicit Buildit(int variant)
            : Base(Type::Buildit, FRAME_BASE + std::clamp(variant, 0, FRAME_COUNT - 1)) {
            addTrait(Trait::Traversable);
            addTrait(Trait::Indestructible);
            addTrait(Trait::Immutable);
        }

        static int clampVariant(int variant) {
            return std::clamp(variant, 0, FRAME_COUNT - 1);
        }

        static int variantOf(const Base& entity) {
            const int tex = entity.getCurrentTextureIndex();
            if (tex < FRAME_BASE || tex >= FRAME_BASE + FRAME_COUNT)
                return 0;
            return tex - FRAME_BASE;
        }

        static int frameOf(int variant) {
            return FRAME_BASE + clampVariant(variant);
        }
    };
}
