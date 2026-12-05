#pragma once
#include <vector>
#include "Cave/Entity/Base.h"

namespace Cave::Entity {

    /**
     * @brief Solid note block. spawnCredit is the chromatic note 0..11.
     * Tile ids 196..207 store that note. extra is the anim mode.
     * Holds frame 0 until pushed (stops on the 3rd frame) or sung (plays all 4).
     */
    class SingerBlock : public Base {
    public:
        static constexpr int NOTE_COUNT = 12;
        static constexpr int FRAME_COUNT = 4;
        static constexpr int BLOCK_BASE = 2521;
        static constexpr int TILE_BASE = 196;
        static constexpr int ANIM_REST = 0;
        static constexpr int ANIM_PUSH = 1;
        static constexpr int ANIM_FULL = 2;

        explicit SingerBlock(int note = 0)
            : Base(Type::SingerBlock, sheet(note)) {
            addTrait(Trait::Immutable);
            spawnCredit = clampNote(note);
            extra = ANIM_REST;
        }

        static int clampNote(int note) {
            if (note < 0) return 0;
            if (note >= NOTE_COUNT) return NOTE_COUNT - 1;
            return note;
        }

        static int note(const Base& e) { return clampNote(e.spawnCredit & 0xFF); }

        static int frameFor(int note, int frame = 0) {
            if (frame < 0) frame = 0;
            if (frame >= FRAME_COUNT) frame = FRAME_COUNT - 1;
            return BLOCK_BASE + clampNote(note) * FRAME_COUNT + frame;
        }

        static const char* label(int note) {
            static constexpr const char* kLabels[NOTE_COUNT] = {
                "1  C", "2  C#", "3  D", "4  D#", "5  E", "6  F",
                "7  F#", "8  G", "9  G#", "10  A", "11  A#", "12  B"
            };
            return kLabels[clampNote(note)];
        }

        static void setNote(Base& e, int noteValue) {
            noteValue = clampNote(noteValue);
            const int band = e.spawnCredit >> 8;
            e.spawnCredit = noteValue | (band << 8);
            e.extra = ANIM_REST;
            e.setAnimation(sheet(noteValue));
            e.setAnimationFrame(0);
        }

        static void beginPush(Base& e) { begin(e, ANIM_PUSH); }
        static void beginFull(Base& e) { begin(e, ANIM_FULL); }

        static void applyVisual(Base& e, int frame, int mode) {
            e.setAnimation(sheet(note(e)));
            e.setAnimationFrame(frame);
            e.extra = mode;
            e.dutyTicks = 0;
        }

        /// @brief Advance one tick. Push holds on frame 2. Full plays through frame 3.
        static void advance(Base& e) {
            if (e.dutyTicks > 0)
                e.dutyTicks--;
            if (e.extra == ANIM_REST) return;
            const int limit = (e.extra == ANIM_PUSH) ? 2 : 3;
            const int frame = e.animation().currentFrame;
            if (frame < limit)
                e.setAnimationFrame(frame + 1);
            else
                e.extra = ANIM_REST;
        }

    private:
        static std::vector<int> framesFor(int note) {
            note = clampNote(note);
            std::vector<int> out;
            out.reserve(FRAME_COUNT);
            for (int i = 0; i < FRAME_COUNT; ++i)
                out.push_back(BLOCK_BASE + note * FRAME_COUNT + i);
            return out;
        }

        static Animation sheet(int note) { return Animation{ framesFor(note), 0 }; }

        static void begin(Base& e, int mode) {
            e.setAnimation(sheet(note(e)));
            e.setAnimationFrame(0);
            e.extra = mode;
            if (mode == ANIM_PUSH)
                e.dutyTicks = 4;
        }
    };
}
