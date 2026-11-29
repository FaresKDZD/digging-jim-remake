#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class HeavenGull
     * @brief Radiozo-style wall seeker/follower that keeps 3x3/corner contact, but
     * turns right (clockwise). On first wall contact it latches facing so travel runs:
     * wall-right -> up, wall-down -> right, wall-left -> down, wall-up -> left.
     * Dead ends use Protozo-style moving-gated turnaround (no hold timer).
     * Every ~5s teleports to a random Space/Water: heavengull_teleport forward on leave,
     * reverse on arrive, then resume seek/follow.
     * spawnCredit = mode; dutyTicks = teleport cooldown; targetIndex = warp dest while out.
     */
    class HeavenGull : public Base {
    public:
        static constexpr int FRAME_BASE = 2408;
        static constexpr int FRAME_COUNT = 8;
        static constexpr int FRAME_BASE_TELEPORT = 2416;
        static constexpr int FRAME_COUNT_TELEPORT = 4;

        /// @brief Ticks between teleport attempts (~5s at 8 game ticks/sec).
        static constexpr int TELEPORT_COOLDOWN = 8 * 5;

        static constexpr int MODE_SEEK = 0;
        static constexpr int MODE_FOLLOW = 1;
        static constexpr int MODE_TELEPORT_OUT = 2;
        static constexpr int MODE_TELEPORT_IN = 3;

        HeavenGull()
            : Base(Type::HeavenGull, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            direction = Cave::Entity::getRandomDirection();
            spawnCredit = MODE_SEEK;
            dutyTicks = TELEPORT_COOLDOWN;
            extra = 0;
            targetIndex = -1;
        }

        static int mode(const Base& ent) { return ent.spawnCredit; }
        static void setMode(Base& ent, int m) { ent.spawnCredit = m; }
        static int cooldown(const Base& ent) { return ent.dutyTicks; }
        static void setCooldown(Base& ent, int ticks) { ent.dutyTicks = ticks; }

        static bool isHeavenGullTexture(int tex) {
            return tex >= FRAME_BASE && tex < FRAME_BASE + FRAME_COUNT;
        }

        static Animation idleAnimation() {
            return Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) };
        }

        /// @brief heavengull_teleport strip; reverse = form-in at destination.
        static Animation teleportAnimation(bool reverse) {
            auto sheet = framesFrom(FRAME_BASE_TELEPORT, FRAME_COUNT_TELEPORT);
            if (!reverse)
                return Animation{ std::move(sheet), 0 };
            std::vector<int> frames;
            frames.reserve(static_cast<size_t>(FRAME_COUNT_TELEPORT));
            for (int i = FRAME_COUNT_TELEPORT - 1; i >= 0; --i)
                frames.push_back(sheet[static_cast<size_t>(i)]);
            return Animation{ std::move(frames), 0 };
        }

    private:
        static std::vector<int> getFrames() {
            return framesFrom(FRAME_BASE, FRAME_COUNT);
        }

        static std::vector<int> framesFrom(int base, int count) {
            std::vector<int> frames;
            frames.reserve(static_cast<size_t>(count));
            for (int i = 0; i < count; ++i)
                frames.push_back(base + i);
            return frames;
        }
    };

}
