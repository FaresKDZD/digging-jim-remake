#pragma once
#include "Cave/Entity/Base.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Emerald
     * @brief Fallable collectible checkpoint. Last collected overwrites.
     * Death then uses Fail→End→Load (costs a life) and respawns Jim at this cell.
     */
    class Emerald : public Base {
    public:
        static constexpr int FRAME_BASE = 2072;
        static constexpr int FRAME_COUNT = 8;

        Emerald()
            : Base(Type::Emerald, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Slippery);
            addTrait(Trait::Traversable);
        }

        static std::vector<int> getFrames() {
            std::vector<int> frames;
            frames.reserve(FRAME_COUNT);
            for (int i = 0; i < FRAME_COUNT; ++i)
                frames.push_back(FRAME_BASE + i);
            return frames;
        }
    };
}
