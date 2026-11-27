#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Mesmer
     * @brief Chases Jim when path-accessible; otherwise jelly-wanders.
     * Teleports every ~3s onto Space/Water — prefers 5 tiles ahead of Jim
     * when he is moving (never onto him), else nearby / closer. Leave plays
     * mesmer_teleport forward; arrive plays it in reverse.
     */
    class Mesmer : public Base {
    public:
        static constexpr int FRAME_BASE = 2353;
        static constexpr int FRAME_COUNT = 8;
        static constexpr int FRAME_BASE_TELEPORT = 2361;
        static constexpr int FRAME_COUNT_TELEPORT = 4;
        /// @brief Hold time after arriving (~0.2s at 8 game ticks/sec), same as Jelly.
        static constexpr int HOLD_TICKS = 2;
        /// @brief Ticks between teleport attempts (~3s at 8 game ticks/sec).
        static constexpr int TELEPORT_COOLDOWN = 24;

        static constexpr int MODE_WANDER = 0;
        static constexpr int MODE_TELEPORT_OUT = 1;
        static constexpr int MODE_TELEPORT_IN = 2;

        Mesmer()
            : Base(Type::Mesmer, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            direction = Cave::Entity::getRandomDirection();
            spawnCredit = MODE_WANDER;
            dutyTicks = TELEPORT_COOLDOWN;
        }

        static int mode(const Base& ent) { return ent.spawnCredit; }
        static void setMode(Base& ent, int m) { ent.spawnCredit = m; }
        static int cooldown(const Base& ent) { return ent.dutyTicks; }
        static void setCooldown(Base& ent, int ticks) { ent.dutyTicks = ticks; }

        static Animation idleAnimation() {
            return Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) };
        }

        /// @brief mesmer_teleport strip; reverse = form-in at destination.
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
