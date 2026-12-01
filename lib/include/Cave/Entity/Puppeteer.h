#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Puppeteer
     * @brief Cave-Gull wanderer that every 5s enters a 10s possess mode: stops,
     * applies a per-tile wave distortion, and forces up to 10 monsters to hunt Jim.
     * Cannot possess Angel / Chaos / Puppeteer / Worm / Puffer / Charger / Mole / Compressor.
     *
     * spawnCredit = mode, extra = phase timer ticks.
     * Base::puppeteerAura / puppeteerOwner carry possess state (moves with entity).
     */
    class Puppeteer : public Base {
    public:
        static constexpr int FRAME_BASE = 2144;
        static constexpr int FRAME_COUNT = 8;
        /// @brief Legacy overlay strip indices (kept for sheet layout; wave FX replaces draw).
        static constexpr int OVERLAY_BASE = 2152;
        static constexpr int OVERLAY_COUNT = 4;
        /// @brief Centres bound per shader pass (batched like Agent).
        static constexpr int WAVE_CENTER_CAP = 8;

        /// @brief Calm wander length (~5s at 8 game ticks/sec).
        static constexpr int WANDER_TICKS = 8 * 5;
        /// @brief Possess hold length (~10s), not counting the reverse outro.
        static constexpr int POSSESS_TICKS = 8 * 10;
        static constexpr int POSSESS_COUNT = 10;

        static constexpr int MODE_WANDER = 0;
        static constexpr int MODE_POSSESS = 1;
        static constexpr int MODE_OUTRO = 2;

        static constexpr int AURA_NONE = 0;
        static constexpr int PHASE_INTRO = 1;
        static constexpr int PHASE_LOOP = 2;
        static constexpr int PHASE_OUTRO = 3;

        Puppeteer()
            : Base(Type::Puppeteer, Animation{ idleFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            direction = Cave::Entity::getRandomDirection();
            spawnCredit = MODE_WANDER;
            extra = 0;
        }

        static int mode(const Base& entity) { return entity.spawnCredit; }
        static void setMode(Base& entity, int m) { entity.spawnCredit = m; }

        static int auraPhase(int aura) { return (aura >> 2) & 3; }
        static int auraFrame(int aura) { return aura & 3; }
        static int makeAura(int phase, int frame) {
            return (phase << 2) | (frame & 3);
        }
        static bool hasAura(const Base& entity) {
            return entity.puppeteerAura != AURA_NONE;
        }
        static bool isHunting(const Base& entity) {
            if (entity.getType() == Type::Puppeteer) return false;
            const int phase = auraPhase(entity.puppeteerAura);
            return phase == PHASE_INTRO || phase == PHASE_LOOP;
        }

        /// @brief True for victims while any possess aura remains (intro/loop/outro).
        static bool isUnderPossess(const Base& entity) {
            return entity.getType() != Type::Puppeteer && hasAura(entity);
        }

        /// @brief True while possess wave FX should run (puppeteer or victim).
        static bool isPossessWaving(const Base& entity) {
            const int phase = auraPhase(entity.puppeteerAura);
            return phase == PHASE_INTRO || phase == PHASE_LOOP;
        }

        static bool canPossess(Type type) {
            if (!isMonster(type)) return false;
            switch (type) {
            case Type::Angel:
            case Type::Chaos:
            case Type::Puppeteer:
            case Type::Worm:
            case Type::WormBody:
            case Type::Puffer:
            case Type::PufferBody:
            case Type::Charger:
            case Type::ChargerBody:
            case Type::Mole:
            case Type::Compressor:
            case Type::FunnelCrazed:
                return false;
            default:
                return true;
            }
        }

        static Animation idleAnimation() {
            return Animation{ idleFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) };
        }

        /// @brief Advance intro ? loop ? outro. Returns true if aura cleared this tick.
        static bool advanceAura(Base& entity) {
            if (!hasAura(entity)) return false;
            int phase = auraPhase(entity.puppeteerAura);
            int frame = auraFrame(entity.puppeteerAura);
            if (phase == PHASE_INTRO) {
                if (frame < OVERLAY_COUNT - 1) {
                    entity.puppeteerAura = makeAura(PHASE_INTRO, frame + 1);
                    return false;
                }
                entity.puppeteerAura = makeAura(PHASE_LOOP, OVERLAY_COUNT - 2);
                return false;
            }
            if (phase == PHASE_LOOP) {
                // Ping-pong the last two frames: 2, 3, 2, 3, ...
                const int a = OVERLAY_COUNT - 2;
                const int b = OVERLAY_COUNT - 1;
                entity.puppeteerAura = makeAura(PHASE_LOOP, frame == a ? b : a);
                return false;
            }
            if (phase == PHASE_OUTRO) {
                if (frame > 0) {
                    entity.puppeteerAura = makeAura(PHASE_OUTRO, frame - 1);
                    return false;
                }
                entity.puppeteerAura = AURA_NONE;
                entity.puppeteerOwner = -1;
                return true;
            }
            entity.puppeteerAura = AURA_NONE;
            entity.puppeteerOwner = -1;
            return true;
        }

        static void startIntroAura(Base& entity, int ownerCell) {
            entity.puppeteerAura = makeAura(PHASE_INTRO, 0);
            entity.puppeteerOwner = ownerCell;
        }

        static void startOutroAura(Base& entity) {
            if (!hasAura(entity)) return;
            entity.puppeteerAura = makeAura(PHASE_OUTRO, OVERLAY_COUNT - 1);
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
