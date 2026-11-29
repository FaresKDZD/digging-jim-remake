#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Viro
     * @brief Protozo-like wall-follower. When a path-reachable monster is nearby it
     * chases at double speed, slides onto it (full-tile overlay), then infects for
     * 5s (one-shot viro_infest overlay). The host then bursts into a 3x3 of new
     * Viros (viro_form).
     *
     * spawnCredit = mode. Host infection: Base::viroInfectFrames / viroInfestOverlay
     * (viroInfestOverlay == MOUNTING while the cosmic overlay into-slide is in progress).
     */
    class Viro : public Base {
    public:
        static constexpr int FRAME_BASE = 2208;
        static constexpr int FRAME_COUNT = 8;
        static constexpr int INFEST_BASE = 2220;
        static constexpr int INFEST_COUNT = 4;

        /// @brief Chebyshev radius for the detect box (center ±7 ? 15x15).
        static constexpr int DETECT_RADIUS = 7;
        /// @brief Infection length (~5s at 64 render fps).
        static constexpr int INFECT_FRAMES = 64 * 5;
        /// @brief Render frames per game tick (matches Utils::TickCounter).
        static constexpr int FRAMES_PER_TICK = 8;
        /// @brief Chase / mount slide speed (matches tryViroChaseStep).
        static constexpr int SLIDE_INC = 8;
        /// @brief Base::viroInfestOverlay while sliding onto the host.
        static constexpr int MOUNTING = -2;

        static constexpr int MODE_WANDER = 0;
        static constexpr int MODE_CHASE = 1;

        Viro()
            : Base(Type::Viro, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            direction = Cave::Entity::getRandomDirection();
            spawnCredit = MODE_WANDER;
            targetIndex = -1;
        }

        static int mode(const Base& entity) { return entity.spawnCredit; }
        static void setMode(Base& entity, int m) { entity.spawnCredit = m; }

        static Animation idleAnimation() {
            return Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) };
        }

        static bool isInfected(const Base& entity) {
            return entity.viroInfectFrames > 0;
        }

        static bool isMounting(const Base& entity) {
            return entity.viroInfestOverlay == MOUNTING;
        }

        /// @brief Host is mid-mount or already infected ? skip as new prey.
        static bool isBusy(const Base& entity) {
            return isInfected(entity) || isMounting(entity);
        }

        /// @brief Hold host movement while mounting or the one-shot infest strip plays.
        /// After the overlay finishes the host may walk again until burst.
        /// Compressor is stationary and must keep running its suck/spit AI while infected.
        static bool isHoldingHost(const Base& entity) {
            if (entity.getType() == Type::Compressor) return false;
            if (isMounting(entity)) return true;
            if (entity.viroInfectFrames <= 0 || entity.viroInfestOverlay < 0)
                return false;
            const int elapsed = INFECT_FRAMES - entity.viroInfectFrames;
            const int local = elapsed / FRAMES_PER_TICK;
            return local < INFEST_COUNT;
        }

        static int infestTexture(int localFrame) {
            if (localFrame < 0) localFrame = 0;
            if (localFrame >= INFEST_COUNT) localFrame = INFEST_COUNT - 1;
            return INFEST_BASE + localFrame;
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
