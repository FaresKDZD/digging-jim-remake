#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Funnel.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class SoulBullet
     * @brief Projectile spawned when a Molder converts an adjacent Soul.
     * Plays the Funnel soul-suck ripple while converting, then pathfinds Jim
     * through solids/objects as an underlay (host stays on top) with a looping
     * center-tile wave so its position stays visible. Explodes on Jim contact.
     *
     * spawnCredit = mode. dutyTicks = wave start frame (-1 none) while converting.
     */
    class SoulBullet : public Base {
    public:
        static constexpr int FRAME_BASE = 2392;
        static constexpr int FRAME_COUNT = 8;
        /// @brief Same ~0.2s ripple as Funnel soul absorb (convert + chase loop).
        static constexpr int WAVE_FRAMES = Funnel::SOUL_WAVE_FRAMES;

        static constexpr int MODE_CONVERT = 0;
        static constexpr int MODE_CHASE = 1;

        SoulBullet()
            : Base(Type::SoulBullet,
                Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            // Tile load / sim-keep restores as chase; Molder sets CONVERT + wave on spawn.
            spawnCredit = MODE_CHASE;
            dutyTicks = -1;
            direction = Cave::Entity::getRandomDirection();
        }

        static int mode(const Base& ent) { return ent.spawnCredit; }
        static void setMode(Base& ent, int m) { ent.spawnCredit = m; }

        static int waveStart(const Base& ent) { return ent.dutyTicks; }
        static void setWaveStart(Base& ent, int frame) { ent.dutyTicks = frame; }
        static void clearWave(Base& ent) { ent.dutyTicks = -1; }
        static bool hasWave(const Base& ent) { return ent.dutyTicks >= 0; }

        static bool isSoulBulletTexture(int tex) {
            return tex >= FRAME_BASE && tex < FRAME_BASE + FRAME_COUNT;
        }

        static Animation idleAnimation() {
            return Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) };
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
