#pragma once
#include "Cave/Entity/Base.h"

namespace Cave::Entity {

    /**
     * @class SoulBulletExplosion
     * @brief Paragon-forming burst left by a crushed / dying SoulBullet.
     */
    class SoulBulletExplosion : public Base {
    public:
        static constexpr int FRAME_BASE = 963;
        static constexpr int FRAME_COUNT = 4;

        SoulBulletExplosion()
            : Base(Type::SoulBulletExplosion, Animation{ getFrames(), 0 }) {
            addTrait(Trait::Transient);
        }

    private:
        static std::vector<int> getFrames() {
            return { FRAME_BASE, FRAME_BASE + 1, FRAME_BASE + 2, FRAME_BASE + 3 };
        }
    };
}
