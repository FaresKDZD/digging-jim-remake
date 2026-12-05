#pragma once
#include <vector>
#include "Cave/Entity/Base.h"

namespace Cave::Entity {

    /**
     * @brief Unstable floor that flips between solid and passable.
     *
     * Solid: first frame, not passable, slippery (things slide off).
     * Then the sheet plays forward and holds the last frame, and the tile
     * becomes a passable underlay. After a second it plays in reverse and
     * locks solid again. If something is still in the cell when it locks,
     * it explodes. Explosions consume it.
     *
     * Phase is stored in extra. Hold timers use spawnCredit (game ticks; 8 = 1s).
     */
    class Flipflop : public Base {
    public:
        static constexpr int FRAME_BASE = 2460;
        static constexpr int FRAME_COUNT = 4;
        static constexpr int HOLD_TICKS = 8;

        static constexpr int PHASE_SOLID = 0;
        static constexpr int PHASE_OPENING = 1;
        static constexpr int PHASE_PASSABLE = 2;
        static constexpr int PHASE_CLOSING = 3;

        Flipflop()
            : Base(Type::Flipflop, Animation{ frames(), 0 }) {
            extra = PHASE_SOLID;
            spawnCredit = HOLD_TICKS;
            applySolid(*this);
        }

        static int phase(const Base& e) { return e.extra; }

        static bool isPassablePhase(int phase) {
            return phase == PHASE_PASSABLE || phase == PHASE_CLOSING;
        }

        static bool isPassable(const Base& e) {
            if (e.getType() != Type::Flipflop)
                return false;
            const int frame = e.getAnimation().currentFrame;
            // Opening lands on the last frame already open.
            if (phase(e) == PHASE_OPENING && frame >= FRAME_COUNT - 1)
                return true;
            if (!isPassablePhase(phase(e)))
                return false;
            // The last two frames of the reverse (1, then 0) are already closed.
            if (phase(e) == PHASE_CLOSING && frame <= 1)
                return false;
            return true;
        }

        /// Drop Empty/Traversable so the cell blocks, without changing phase or frame.
        static void seal(Base& e) {
            e.removeTrait(Trait::Empty);
            e.removeTrait(Trait::Traversable);
            e.removeTrait(Trait::Free);
            e.addTrait(Trait::Slippery);
        }

        static void applySolid(Base& e) {
            e.extra = PHASE_SOLID;
            seal(e);
            e.setAnimationFrame(0);
        }

        static void applyPassable(Base& e) {
            e.removeTrait(Trait::Slippery);
            e.removeTrait(Trait::Free);
            e.addTrait(Trait::Empty);
            e.addTrait(Trait::Traversable);
        }

    private:
        static std::vector<int> frames() {
            std::vector<int> out;
            out.reserve(FRAME_COUNT);
            for (int i = 0; i < FRAME_COUNT; ++i)
                out.push_back(FRAME_BASE + i);
            return out;
        }
    };
}
