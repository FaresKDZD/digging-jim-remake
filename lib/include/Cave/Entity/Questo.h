#pragma once
#include <vector>
#include "Cave/Entity/Base.h"

namespace Cave::Entity {

    /**
     * @brief Idle character. Holds the first questo.png frame, sometimes blinks,
     * and plays a short questo_aaa.png reaction when Jim steps into the 9x9 around it.
     *
     * Mode is the low byte of extra. Bit 8 latches the reaction until Jim leaves.
     * spawnCredit is a 64Hz frame timer. targetIndex is the blink step or aaa frame.
     */
    class Questo : public Base {
    public:
        static constexpr int IDLE_BASE = 2464;
        static constexpr int IDLE_COUNT = 3;
        static constexpr int AAA_BASE = 2467;
        static constexpr int AAA_COUNT = 10;
        /// @brief Proximity chatter only uses the first four aaa frames.
        static constexpr int TALK_FRAMES = 4;

        static constexpr int MODE_IDLE = 0;
        static constexpr int MODE_BLINK = 1;
        static constexpr int MODE_TALK = 2;
        static constexpr int MODE_SUCK_OPEN = 3;
        static constexpr int MODE_SUCK = 4;
        static constexpr int MODE_SUCK_CLOSE = 5;
        static constexpr int MODE_DONE_OPEN = 6;
        static constexpr int MODE_DONE_HOLD = 7;
        static constexpr int MODE_DONE_REST = 8;

        static constexpr int KIND_NONE = 0;
        static constexpr int KIND_KILL = 1;
        static constexpr int KIND_CAPTURE = 2;
        static constexpr int KIND_PETS = 3;
        static constexpr int COUNT_MAX = 99;

        static constexpr int FRAMES_PER_SEC = 64;
        static constexpr int IDLE_WAIT = 3 * FRAMES_PER_SEC;
        static constexpr int TALK_TIME = 3 * FRAMES_PER_SEC;
        static constexpr int BUBBLE_TIME = FRAMES_PER_SEC / 2;
        static constexpr int HOLD_TIME = 3 * FRAMES_PER_SEC;
        static constexpr int ALT_TIME = (FRAMES_PER_SEC * 3) / 4;
        static constexpr int STEP_FRAMES = 8;
        static constexpr int LATCH = 1 << 8;

        Questo()
            : Base(Type::Questo, Animation{ idleFrames(), 0 }) {
            extra = MODE_IDLE;
            spawnCredit = IDLE_WAIT;
            targetIndex = 0;
            dutyTicks = -1;
            homeIndex = pack(KIND_KILL, static_cast<int>(Type::Protozo), 1);
        }

        static int pack(int kind, int monster, int count) {
            if (count < 1) count = 1;
            if (count > COUNT_MAX) count = COUNT_MAX;
            return (kind & 0xFF) | ((monster & 0xFFFF) << 8) | (count << 24);
        }
        static int kind(const Base& e) {
            if (e.homeIndex < 0) return KIND_NONE;
            return e.homeIndex & 0xFF;
        }
        static Type monster(const Base& e) {
            if (e.homeIndex < 0) return Type::NoType;
            return static_cast<Type>((e.homeIndex >> 8) & 0xFFFF);
        }
        static int count(const Base& e) {
            if (e.homeIndex < 0) return 0;
            int n = (e.homeIndex >> 24) & 0xFF;
            if (n < 1) n = 1;
            if (n > COUNT_MAX) n = COUNT_MAX;
            return n;
        }
        static void setQuest(Base& e, int kind, int monster, int count) {
            e.homeIndex = pack(kind, monster, count);
            e.dutyTicks = count;
        }
        static int remaining(const Base& e) {
            if (e.dutyTicks < 0) return count(e);
            return e.dutyTicks;
        }

        static int mode(const Base& e) { return e.extra & 0xFF; }
        static bool latched(const Base& e) { return (e.extra & LATCH) != 0; }

        static void setMode(Base& e, int mode, bool latch) {
            e.extra = (mode & 0xFF) | (latch ? LATCH : 0);
        }

        static void showIdle(Base& e, int frame) {
            e.setAnimation(Animation{ idleFrames(), 0 });
            e.setAnimationFrame(frame);
        }

        static void showAaa(Base& e, int frame) {
            e.setAnimation(Animation{ aaaFrames(), 0 });
            e.setAnimationFrame(frame);
        }

        static std::vector<int> idleFrames() {
            std::vector<int> out;
            out.reserve(IDLE_COUNT);
            for (int i = 0; i < IDLE_COUNT; ++i)
                out.push_back(IDLE_BASE + i);
            return out;
        }

        static std::vector<int> aaaFrames() {
            std::vector<int> out;
            out.reserve(AAA_COUNT);
            for (int i = 0; i < AAA_COUNT; ++i)
                out.push_back(AAA_BASE + i);
            return out;
        }
    };
}
