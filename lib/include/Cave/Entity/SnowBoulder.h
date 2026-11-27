#pragma once
#include <algorithm>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Jim.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class SnowBoulder
     * @brief Falls and can be pushed like a boulder.
     * Sprite frames are random variants, not an animation.
     * Landing spawns a 3×3 freeze zone (overlay frames 0–1) for IMPACT_ZONE_FRAMES.
     */
    class SnowBoulder : public Base {
    public:
        static constexpr int FRAME_BASE = 2260;
        static constexpr int FRAME_COUNT = 4;
        /// @brief Ground frost around impact (3 seconds at freeze clock).
        static constexpr int IMPACT_ZONE_FRAMES = Jim::FREEZE_COLD_FPS * 3;
        /// @brief Jim / monster immobilization when entering the zone (2 seconds).
        static constexpr int IMPACT_FREEZE_FRAMES = Jim::FREEZE_LOCK_FRAMES;

        SnowBoulder()
            : SnowBoulder(Utils::randomInteger(0, FRAME_COUNT - 1)) {}

        explicit SnowBoulder(int variant)
            : Base(Type::SnowBoulder, FRAME_BASE + std::clamp(variant, 0, FRAME_COUNT - 1)) {
            addTrait(Trait::Pushable);
            addTrait(Trait::Slippery);
        }
    };
}
