#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Funnel
     * @brief Jelly-like wanderer that pulls Souls in an 11x11 area under itself.
     * After collecting 10 Souls it plays become-crazed, then becomes FunnelCrazed.
     */
    class Funnel : public Base {
    public:
        static constexpr int FRAME_BASE = 2335;
        static constexpr int FRAME_COUNT = 8;
        /// @brief funnel_become_crazed.png — shared forward/reverse morph with FunnelCrazed.
        static constexpr int FRAME_BASE_BECOME = 2351;
        static constexpr int FRAME_COUNT_BECOME = 2;
        /// @brief Hold time after arriving (~0.2s at 8 game ticks/sec), same as Jelly.
        static constexpr int HOLD_TICKS = 2;
        /// @brief Chebyshev radius for the 11x11 suck zone (5 + self + 5).
        static constexpr int SUCK_RADIUS = 5;
        static constexpr int SOULS_TO_CRAZE = 10;

        static constexpr int MODE_WANDER = 0;
        /// @brief Mid soul-into slide under the funnel body.
        static constexpr int MODE_ABSORB = 1;
        /// @brief Playing become-crazed forward before swapping to FunnelCrazed.
        static constexpr int MODE_BECOME_CRAZED = 2;

        Funnel()
            : Base(Type::Funnel, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            direction = Cave::Entity::getRandomDirection();
            spawnCredit = MODE_WANDER;
            stuckTicks = 0;
        }

        static int mode(const Base& ent) { return ent.spawnCredit; }
        static void setMode(Base& ent, int m) { ent.spawnCredit = m; }
        static int soulsCollected(const Base& ent) { return ent.stuckTicks; }
        static void setSoulsCollected(Base& ent, int n) { ent.stuckTicks = n; }

        static bool isFunnelTexture(int tex) {
            return (tex >= FRAME_BASE && tex < FRAME_BASE + FRAME_COUNT)
                || (tex >= FRAME_BASE_BECOME && tex < FRAME_BASE_BECOME + FRAME_COUNT_BECOME);
        }

        static Animation idleAnimation() {
            return Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) };
        }

        static Animation becomeCrazedAnimation() {
            return Animation{ framesFrom(FRAME_BASE_BECOME, FRAME_COUNT_BECOME), 0 };
        }

    private:
        static std::vector<int> getFrames() {
            return framesFrom(FRAME_BASE, FRAME_COUNT);
        }

        static std::vector<int> framesFrom(int base, int count) {
            std::vector<int> frames;
            frames.reserve(count);
            for (int i = 0; i < count; ++i)
                frames.push_back(base + i);
            return frames;
        }
    };

    /**
     * @class FunnelCrazed
     * @brief Temporary unkillable chase form after a Funnel banks 10 Souls.
     * Wears elixir color waves; lasts CRAZE_TICKS then plays become reverse and reverts.
     */
    class FunnelCrazed : public Base {
    public:
        static constexpr int FRAME_BASE = 2343;
        static constexpr int FRAME_COUNT = 8;
        static constexpr int FRAME_BASE_BECOME = Funnel::FRAME_BASE_BECOME;
        static constexpr int FRAME_COUNT_BECOME = Funnel::FRAME_COUNT_BECOME;
        /// @brief 15 seconds at 8 game ticks/sec.
        static constexpr int CRAZE_TICKS = 120;

        static constexpr int MODE_CHASE = 0;
        /// @brief Playing become-crazed reverse before swapping back to Funnel.
        static constexpr int MODE_BECOME_NORMAL = 1;

        FunnelCrazed()
            : Base(Type::FunnelCrazed,
                Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            // Crushable so fallables detonate on impact; Indestructible so it survives.
            addTrait(Trait::Crushable);
            addTrait(Trait::Indestructible);
            direction = Cave::Entity::getRandomDirection();
            dutyTicks = CRAZE_TICKS;
            spawnCredit = MODE_CHASE;
        }

        static int mode(const Base& ent) { return ent.spawnCredit; }
        static void setMode(Base& ent, int m) { ent.spawnCredit = m; }

        static bool isFunnelCrazedTexture(int tex) {
            return (tex >= FRAME_BASE && tex < FRAME_BASE + FRAME_COUNT)
                || (tex >= FRAME_BASE_BECOME && tex < FRAME_BASE_BECOME + FRAME_COUNT_BECOME);
        }

        static Animation idleAnimation() {
            return Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) };
        }

        /// @brief Same sheet as become-crazed, played reverse (crazed ? normal).
        static Animation becomeNormalAnimation() {
            std::vector<int> frames;
            frames.reserve(FRAME_COUNT_BECOME);
            for (int i = FRAME_COUNT_BECOME - 1; i >= 0; --i)
                frames.push_back(FRAME_BASE_BECOME + i);
            return Animation{ std::move(frames), 0 };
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
