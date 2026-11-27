#pragma once
#include <vector>
#include "Cave/Entity/Base.h"

namespace Cave::Entity {

    /**
     * @class NebulaRegen
     * @brief Plays nebula_regenerate.png (~1s / 8 ticks) then becomes Nebula.
     * Diggable while regenerating; dug cells wait DELAY_TICKS before this starts.
     */
    class NebulaRegen : public Base {
    public:
        static constexpr int FRAME_BASE = 2300;
        static constexpr int FRAME_COUNT = 8;
        /// @brief Game ticks of empty Space before the regenerate strip begins (~1s).
        static constexpr int DELAY_TICKS = 8;

        NebulaRegen()
            : Base(Type::NebulaRegen, Animation{ getFrames(), 0 }) {
            addTrait(Trait::Transient);
            addTrait(Trait::Free);
            addTrait(Trait::Traversable);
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
