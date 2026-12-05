#pragma once
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Type.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Shale
     * @brief Diggable ground like dirt. Frames in shale.png are random variants,
     * not an animation loop. Each tile also picks a random 0/90/180/270 rotation
     * (stored in extra) for more variety. Water-loggable so it can sit under water.
     */
    class Shale : public Base {
    public:
        static constexpr int FRAME_BASE = 2428;
        static constexpr int FRAME_COUNT = 8;

        /// @brief Placeable shale with a random variant frame and rotation.
        Shale()
            : Shale(Utils::randomInteger(0, 3) * 90) {}

        /// @brief Shale with an explicit rotation (0/90/180/270). Used when
        /// loading from tile ids so undo/redo and save keep the same facing.
        explicit Shale(int degrees)
            : Base(Type::Shale, Utils::randomInteger(FRAME_BASE, FRAME_BASE + FRAME_COUNT - 1)) {
            addTrait(Trait::Static);
            addTrait(Trait::Free);
            addTrait(Trait::Traversable);
            extra = (degrees == 90 || degrees == 180 || degrees == 270) ? degrees : 0;
        }

        static bool isShaleTexture(int tex) {
            return tex >= FRAME_BASE && tex < FRAME_BASE + FRAME_COUNT;
        }

        /// @brief Clockwise degrees 0/90/180/270 stored in extra.
        static int rotationDegrees(const Base& ent) {
            const int r = ent.extra;
            if (r == 90 || r == 180 || r == 270) return r;
            return 0;
        }
    };
}
