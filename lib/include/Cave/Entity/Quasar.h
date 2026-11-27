#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Quasar
     * @brief Protozo-style wanderer. On clear orthogonal LOS to Jim it winds up,
     * fires a rotating beam overlay through the line (kills during the loop phase),
     * then winds the attack down and resumes wandering.
     */
    class Quasar : public Base {
    public:
        static constexpr int FRAME_BASE = 2180;
        static constexpr int FRAME_COUNT = 8;
        static constexpr int ATTACK_BASE = 2188;
        static constexpr int ATTACK_COUNT = 4;
        static constexpr int BEAM_BASE = 2192;
        static constexpr int BEAM_COUNT = 4;
        /// @brief Max beams bound per quasar_beam_wave.frag pass.
        static constexpr int WAVE_BEAM_CAP = 8;

        static constexpr int MODE_WANDER = 0;
        static constexpr int MODE_WINDUP = 1;
        static constexpr int MODE_BEAM = 2;
        static constexpr int MODE_WINDDOWN = 3;

        /// @brief Beam sub-phase stored in targetIndex while MODE_BEAM (homeIndex stays -1).
        static constexpr int BEAM_HOLD0 = 0;
        static constexpr int BEAM_HOLD1 = 1;
        static constexpr int BEAM_KILL = 2;
        static constexpr int BEAM_OUT = 3;

        /// @brief 0.5s hold on beam frame 0 (@ 8 ticks/sec).
        static constexpr int BEAM_HOLD0_TICKS = 4;
        /// @brief One tick on frame 1 at normal anim rate, then the kill loop.
        static constexpr int BEAM_HOLD1_TICKS = 1;
        /// @brief 3s kill loop alternating frames 2/3 (1 tick per frame).
        static constexpr int BEAM_KILL_TICKS = 24;
        /// @brief One tick per frame while playing the beam out reverse (normal anim rate).
        static constexpr int BEAM_OUT_PER_FRAME = 1;
        /// @brief 2s after an attack before another beam can start (@ 8 ticks/sec).
        static constexpr int COOLDOWN_TICKS = 16;

        Quasar()
            : Base(Type::Quasar, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            direction = Cave::Entity::getRandomDirection();
            spawnCredit = MODE_WANDER;
            extra = 0;
            homeIndex = -1;
            targetIndex = BEAM_HOLD0;
        }

        static Animation idleAnimation() {
            return Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) };
        }

        static Animation attackAnimation(bool reverse = false) {
            Animation anim{ getAttackFrames(), reverse ? ATTACK_COUNT - 1 : 0 };
            anim.reverse = reverse;
            return anim;
        }

        static int beamTexture(int localFrame) {
            if (localFrame < 0) localFrame = 0;
            if (localFrame >= BEAM_COUNT) localFrame = BEAM_COUNT - 1;
            return BEAM_BASE + localFrame;
        }

        static bool isAttacking(const Base& ent) {
            return ent.getType() == Type::Quasar
                && (ent.spawnCredit == MODE_WINDUP
                    || ent.spawnCredit == MODE_BEAM
                    || ent.spawnCredit == MODE_WINDDOWN);
        }

        static bool isBeamActive(const Base& ent) {
            return ent.getType() == Type::Quasar && ent.spawnCredit == MODE_BEAM;
        }

        static bool isBeamKilling(const Base& ent) {
            return isBeamActive(ent) && ent.targetIndex == BEAM_KILL;
        }

        /// @brief SFML clockwise degrees so the sprite TOP (opposite tentacles) faces `dir`.
        /// Default art has the crown/top at -Y and tentacles at +Y.
        static int facingDegrees(Direction dir) {
            switch (dir) {
            case Direction::UP: return 0;
            case Direction::RIGHT: return 90;
            case Direction::DOWN: return 180;
            case Direction::LEFT: return 270;
            default: return 0;
            }
        }

    private:
        static std::vector<int> getFrames() {
            std::vector<int> frames;
            frames.reserve(FRAME_COUNT);
            for (int i = 0; i < FRAME_COUNT; ++i)
                frames.push_back(FRAME_BASE + i);
            return frames;
        }

        static std::vector<int> getAttackFrames() {
            std::vector<int> frames;
            frames.reserve(ATTACK_COUNT);
            for (int i = 0; i < ATTACK_COUNT; ++i)
                frames.push_back(ATTACK_BASE + i);
            return frames;
        }
    };

}
