#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @brief Wanders like a Jelly until a player is in the 9x9, then sings one
     * song for the whole level. The song is 10 scale-step notes. After the
     * player has heard it, pushing singer blocks in that order solves it.
     *
     * homeIndex: song flag, heard flag, easy flag, and notes 0-4 (base 12).
     * dutyTicks: notes 5-9 on a hard song. extra / stuckTicks / targetIndex are
     * mode scratch and are given back to the jelly wander while idle.
     */
    class Singer : public Base {
    public:
        static constexpr int IDLE_BASE = 2485;
        static constexpr int IDLE_COUNT = 8;
        static constexpr int SING_BASE = 2493;
        static constexpr int SING_COUNT = 8;
        static constexpr int LISTEN_BASE = 2501;
        static constexpr int LISTEN_COUNT = 4;
        static constexpr int WRONG_BASE = 2505;
        static constexpr int WRONG_COUNT = 4;
        static constexpr int CORRECT_BASE = 2509;
        static constexpr int CORRECT_COUNT = 4;
        static constexpr int IDLE_OK_BASE = 2513;
        static constexpr int IDLE_OK_COUNT = 8;

        static constexpr int HOLD_TICKS = 2;
        static constexpr int SING_RADIUS = 4;
        static constexpr int SONG_LEN = 10;
        static constexpr int EASY_LEN = 5;
        /// @brief 0.5s at the 8 Hz game tick.
        static constexpr int NOTE_TICKS = 4;
        /// @brief Wrong pose, 2 seconds.
        static constexpr int WRONG_TICKS = 16;
        /// @brief Quiet gap after one full song, 3 seconds at the 8 Hz tick.
        static constexpr int REST_TICKS = 24;

        static constexpr int MODE_IDLE = 0;
        static constexpr int MODE_SING = 1;
        static constexpr int MODE_LISTEN = 2;
        static constexpr int MODE_WRONG = 3;
        static constexpr int MODE_CORRECT = 4;
        static constexpr int MODE_IDLE_OK = 5;
        static constexpr int MODE_IN_DOOR = 6;
        static constexpr int MODE_REST = 7;

        static constexpr int SONG_FLAG = 1 << 20;
        static constexpr int HEARD_FLAG = 1 << 21;
        /// @brief Easy songs are 5 notes. Clear means the original 10-note song.
        static constexpr int EASY_FLAG = 1 << 22;
        static constexpr int NOTE_MASK = (1 << 20) - 1;
        /// @brief Band lives in homeIndex bits 24..31 so the song pack stays intact.
        static constexpr int BAND_SHIFT = 24;

        Singer()
            : Base(Type::Singer, anim(IDLE_BASE, IDLE_COUNT)) {
            addTrait(Trait::Crushable);
            spawnCredit = MODE_IDLE;
            targetIndex = -1;
            extra = 0;
            homeIndex = -1;
        }

        static int mode(const Base& e) { return e.spawnCredit; }
        static bool isSinging(const Base& e) { return e.spawnCredit == MODE_SING; }
        static bool hasSong(const Base& e) { return e.homeIndex >= 0 && (e.homeIndex & SONG_FLAG) != 0; }
        static bool hasHeard(const Base& e) { return hasSong(e) && (e.homeIndex & HEARD_FLAG) != 0; }
        static bool isEasy(const Base& e) { return e.homeIndex > 0 && (e.homeIndex & EASY_FLAG) != 0; }
        static int songLength(const Base& e) { return isEasy(e) ? EASY_LEN : SONG_LEN; }

        static void markHeard(Base& e) {
            if (hasSong(e)) e.homeIndex |= HEARD_FLAG;
        }

        static void ensureSong(Base& e) {
            if (hasSong(e)) return;
            const int easy = (e.homeIndex > 0) ? (e.homeIndex & EASY_FLAG) : 0;
            const int len = easy ? EASY_LEN : SONG_LEN;
            int notes[SONG_LEN] = {};
            rollSong(notes, len);
            const int band = (e.homeIndex > 0) ? ((e.homeIndex >> BAND_SHIFT) & 0xFF) : 0;
            e.homeIndex = SONG_FLAG | easy | pack5(notes) | (band << BAND_SHIFT);
            e.dutyTicks = (len > 5) ? pack5(notes + 5) : 0;
        }

        static int noteAt(const Base& e, int index) {
            if (index < 0 || index >= songLength(e) || !hasSong(e)) return 0;
            int packed = (index < 5) ? (e.homeIndex & NOTE_MASK) : e.dutyTicks;
            int slot = (index < 5) ? index : index - 5;
            int n[5];
            unpack5(packed, n);
            return n[slot];
        }

        static void showIdle(Base& e) { show(e, MODE_IDLE, IDLE_BASE, IDLE_COUNT); }
        static void showSing(Base& e) { show(e, MODE_SING, SING_BASE, SING_COUNT); }
        static void showListen(Base& e) { show(e, MODE_LISTEN, LISTEN_BASE, LISTEN_COUNT); }
        static void showWrong(Base& e) { show(e, MODE_WRONG, WRONG_BASE, WRONG_COUNT); }
        static void showCorrect(Base& e) { show(e, MODE_CORRECT, CORRECT_BASE, CORRECT_COUNT); }
        static void showIdleCorrect(Base& e) { show(e, MODE_IDLE_OK, IDLE_OK_BASE, IDLE_OK_COUNT); }

        static std::vector<int> idleFrames() { return frames(IDLE_BASE, IDLE_COUNT); }
        static Animation idleAnimation() { return Animation{ idleFrames(), 0 }; }

    private:
        static void show(Base& e, int modeValue, int base, int count) {
            e.spawnCredit = modeValue;
            e.setAnimation(anim(base, count));
            e.setAnimationFrame(0);
        }

        static Animation anim(int base, int count) { return Animation{ frames(base, count), 0 }; }

        static std::vector<int> frames(int base, int count) {
            std::vector<int> out;
            out.reserve(count);
            for (int i = 0; i < count; ++i)
                out.push_back(base + i);
            return out;
        }

        static int pack5(const int* n) {
            int v = 0;
            for (int i = 0; i < 5; ++i)
                v = v * 12 + (n[i] & 15);
            return v;
        }

        static void unpack5(int packed, int* n) {
            for (int i = 4; i >= 0; --i) {
                n[i] = packed % 12;
                packed /= 12;
            }
        }

        static void rollSong(int* notes, int length) {
            struct Scale { int count; int degree[7]; };
            // Major, natural/harmonic/melodic minor, the church modes, and both pentatonics.
            static constexpr Scale kScales[] = {
                { 7, { 0, 2, 4, 5, 7, 9, 11 } },
                { 7, { 0, 2, 3, 5, 7, 8, 10 } },
                { 7, { 0, 2, 3, 5, 7, 8, 11 } },
                { 7, { 0, 2, 3, 5, 7, 9, 11 } },
                { 7, { 0, 2, 3, 5, 7, 9, 10 } },
                { 7, { 0, 1, 3, 5, 7, 8, 10 } },
                { 7, { 0, 2, 4, 6, 7, 9, 11 } },
                { 7, { 0, 2, 4, 5, 7, 9, 10 } },
                { 7, { 0, 1, 3, 5, 6, 8, 10 } },
                { 5, { 0, 2, 4, 7, 9, 0, 0 } },
                { 5, { 0, 3, 5, 7, 10, 0, 0 } },
            };
            constexpr int kScaleCount = 11;
            const Scale& scale = kScales[Utils::randomInteger(0, kScaleCount - 1)];
            const int root = Utils::randomInteger(0, 11);
            int degree = Utils::randomInteger(0, scale.count - 1);
            for (int i = 0; i < length; ++i) {
                notes[i] = (root + scale.degree[degree]) % 12;
                const int dir = Utils::randomInteger(0, 1) == 0 ? -1 : 1;
                degree = (degree + dir + scale.count) % scale.count;
            }
        }
    };

    /// @brief Shared band id for Singer, Singer Door, and Singer Block. 0 matches 0.
    inline constexpr int SINGER_BAND_MAX = 99;

    inline int clampSingerBand(int band) {
        if (band < 0) return 0;
        if (band > SINGER_BAND_MAX) return SINGER_BAND_MAX;
        return band;
    }

    inline int singerBand(const Base& e) {
        switch (e.getType()) {
        case Type::Singer:
            return (e.homeIndex > 0) ? ((e.homeIndex >> Singer::BAND_SHIFT) & 0xFF) : 0;
        case Type::SingerDoor:
            return clampSingerBand(e.spawnCredit);
        case Type::SingerBlock:
            return clampSingerBand(e.spawnCredit >> 8);
        default:
            return 0;
        }
    }

    inline void setSingerBand(Base& e, int band) {
        band = clampSingerBand(band);
        switch (e.getType()) {
        case Type::Singer: {
            const bool hasSong = e.homeIndex > 0 && (e.homeIndex & Singer::SONG_FLAG) != 0;
            if (!hasSong) {
                const int easy = (e.homeIndex > 0) ? (e.homeIndex & Singer::EASY_FLAG) : 0;
                const int packed = easy | (band << Singer::BAND_SHIFT);
                e.homeIndex = (packed == 0) ? -1 : packed;
                break;
            }
            e.homeIndex = (e.homeIndex & 0x00FFFFFF) | (band << Singer::BAND_SHIFT);
            break;
        }
        case Type::SingerDoor:
            e.spawnCredit = band;
            break;
        case Type::SingerBlock:
            e.spawnCredit = (e.spawnCredit & 0xFF) | (band << 8);
            break;
        default:
            break;
        }
    }

    /// @brief Easy songs are stored beside the band so copy, save, and resize keep them.
    inline constexpr int SINGER_EASY_BIT = 1 << 8;

    inline bool singerEasy(const Base& e) {
        return e.getType() == Type::Singer && Singer::isEasy(e);
    }

    inline void setSingerEasy(Base& e, bool easy) {
        if (e.getType() != Type::Singer) return;
        int hi = e.homeIndex;
        if (hi <= 0) hi = 0;
        const bool hadSong = (hi & Singer::SONG_FLAG) != 0;
        if (hadSong && Singer::isEasy(e) != easy) {
            const int band = (hi >> Singer::BAND_SHIFT) & 0xFF;
            hi = band << Singer::BAND_SHIFT;
            e.dutyTicks = 0;
        }
        if (easy) hi |= Singer::EASY_FLAG;
        else hi &= ~Singer::EASY_FLAG;
        e.homeIndex = (hi == 0) ? -1 : hi;
    }

    inline int singerPersistPacked(const Base& e) {
        int packed = singerBand(e);
        if (singerEasy(e)) packed |= SINGER_EASY_BIT;
        return packed;
    }

    inline void applySingerPersist(Base& e, int packed) {
        setSingerBand(e, packed & 0xFF);
        if (e.getType() == Type::Singer)
            setSingerEasy(e, (packed & SINGER_EASY_BIT) != 0);
    }
}
