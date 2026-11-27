#pragma once
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Cave/Entity/Jim.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Yeti
     * @brief Wall-follows empty space like Protozo. Immune to impact freeze;
     * leaves single-cell freeze trail tiles behind as it walks.
     */
    class Yeti : public Base {
    public:
        static constexpr int FRAME_BASE = 2264;
        static constexpr int FRAME_COUNT = 8;
        /// @brief Freeze trail lifetime (3 seconds at freeze clock).
        static constexpr int TRAIL_FRAMES = Jim::FREEZE_COLD_FPS * 3;

        Yeti()
            : Base(Type::Yeti, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            direction = Cave::Entity::getRandomDirection();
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
