#pragma once
#include <vector>
#include "Cave/Entity/Base.h"

namespace Cave::Entity {

    /**
     * @class ViroExplosion
     * @brief Forming burst from a Viro-infected death (viro_form strip). Becomes a
     * Viro after the animation — the 3x3 blast yields nine Viros.
     */
    class ViroExplosion : public Base {
    public:
        /// @brief After Viro infest overlay (2220–2223).
        static constexpr int FRAME_BASE = 2216;
        static constexpr int FRAME_COUNT = 4;

        ViroExplosion()
            : Base(Type::ViroExplosion, Animation{ getFrames(), 0 }) {
            addTrait(Trait::Transient);
        }

    private:
        static std::vector<int> getFrames() {
            return { FRAME_BASE, FRAME_BASE + 1, FRAME_BASE + 2, FRAME_BASE + 3 };
        }
    };
}
