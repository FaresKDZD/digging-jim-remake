#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Buoya
     * @brief Water-surface floater that hunts Jim horizontally with a short lag.
     *
     * Only moves in water. Out of water it falls and soft-lands (no monster crush),
     * and is Slippery so fallables slide off it. In water it rises to the surface,
     * then chases Jim's column left/right with a ~0.4s reaction delay.
     */
    class Buoya : public Base {
    public:
        static constexpr int FRAME_BASE = 2436;
        static constexpr int FRAME_COUNT = 8;

        /// @brief Wall-clock logic frames behind Jim's column (0.4s at 64 Hz).
        static constexpr int LAG_FRAMES = 26; // 0.4 * 64

        Buoya()
            : Base(Type::Buoya, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            // Slippery while dry (cleared in water by updateBuoya).
            addTrait(Trait::Slippery);
            direction = Utils::randomInteger(0, 1) == 0 ? Direction::LEFT : Direction::RIGHT;
            // spawnCredit = lagged Jim column (-1 until first sample).
            spawnCredit = -1;
            dutyTicks = 0;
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
