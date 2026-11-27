#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Sentinel
     * @brief Cave Gull wall-follower. Every 10s freezes and emits one expanding
     * square wave (21x21). Monsters touched by the front gain a protective bubble
     * (1 explosion absorb). Cannot protect itself; can protect other Sentinels.
     *
     * spawnCredit = mode, extra = wander timer / pulse timer ticks.
     * Bubble state lives on the protected entity (sentinelBubble / sentinelBubbleTicks).
     */
    class Sentinel : public Base {
    public:
        static constexpr int FRAME_BASE = 2196;
        static constexpr int FRAME_COUNT = 8;
        static constexpr int BUBBLE_BASE = 2204;
        static constexpr int BUBBLE_COUNT = 4;

        /// @brief Inclusive half-extent of the 21x21 protect box: dx,dy in [-HALF, HALF].
        static constexpr int AREA_HALF = 10;
        /// @brief Centres / ages bound per sentinel_wave.frag pass.
        static constexpr int WAVE_CENTER_CAP = 8;

        /// @brief Wander between pulses (~10s at 8 ticks/sec).
        static constexpr int WANDER_TICKS = 8 * 10;
        /// @brief Expanding wave duration (~2s) before the Sentinel resumes moving.
        static constexpr int WAVE_TICKS = 8 * 2;
        /// @brief Render frames per game tick (matches Utils::TickCounter).
        static constexpr int FRAMES_PER_TICK = 8;
        /// @brief Hold protective bubble after intro (~10s).
        static constexpr int BUBBLE_HOLD_TICKS = 8 * 10;

        static constexpr int MODE_WANDER = 0;
        static constexpr int MODE_PULSE = 1;

        static constexpr int BUBBLE_NONE = 0;
        static constexpr int BUBBLE_INTRO = 1;
        static constexpr int BUBBLE_HOLD = 2;
        static constexpr int BUBBLE_OUTRO = 3;

        Sentinel()
            : Base(Type::Sentinel, Animation{ idleFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            direction = Cave::Entity::getRandomDirection();
            spawnCredit = MODE_WANDER;
            extra = 0;
        }

        static bool isPulsing(const Base& ent) {
            return ent.getType() == Type::Sentinel && ent.spawnCredit == MODE_PULSE;
        }

        static bool hasBubble(const Base& ent) {
            return ent.sentinelBubble != BUBBLE_NONE;
        }

        static Animation idleAnimation() {
            return Animation{ idleFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) };
        }

        static int bubbleTexture(int localFrame) {
            if (localFrame < 0) localFrame = 0;
            if (localFrame >= BUBBLE_COUNT) localFrame = BUBBLE_COUNT - 1;
            return BUBBLE_BASE + localFrame;
        }

        static void startBubble(Base& ent) {
            ent.sentinelBubble = BUBBLE_INTRO;
            ent.sentinelBubbleTicks = 0;
        }

        static void clearBubble(Base& ent) {
            ent.sentinelBubble = BUBBLE_NONE;
            ent.sentinelBubbleTicks = 0;
        }

    private:
        static std::vector<int> idleFrames() {
            std::vector<int> frames;
            frames.reserve(FRAME_COUNT);
            for (int i = 0; i < FRAME_COUNT; ++i)
                frames.push_back(FRAME_BASE + i);
            return frames;
        }
    };

}
