#pragma once
#include "Cave/Entity/Base.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Boulder
     * @brief They fall down if there's no support under them and falls off unstable surfaces such as diamonds, other boulders and brick walls.
     * They are quite dangerous when falling down, but also useful for hitting enemies.
     * Jim can push boulders around with a little effort.
     *
     * Zohal-laid boulders use spawnCredit for wave phase and targetIndex for the
     * wave start frame (globalCounter):
     *   WAVE_RELEASE — expand-out ripple on lay (~1s)
     *   WAVE_LAID    — marked, waiting to land / settle
     *   WAVE_SHRINK  — land shrink-to-center ripple; removed mid-effect
     */
    class Boulder : public Base {
    public:
        static constexpr int FRAME_FIRST = 84;
        static constexpr int FRAME_LAST = 87;

        static constexpr int WAVE_RELEASE = 1;
        static constexpr int WAVE_LAID = 2;
        static constexpr int WAVE_SHRINK = 3;

        /// @brief Centres / ages bound per zohal_boulder_wave.frag pass.
        static constexpr int WAVE_CENTER_CAP = 8;
        /// @brief Release / shrink wave duration in game ticks (~1s at 8 ticks/sec).
        static constexpr int WAVE_TICKS = 8;
        /// @brief Render frames per game tick (matches Utils::TickCounter).
        static constexpr int FRAMES_PER_TICK = 8;
        /// @brief Age at which a shrinking Zohal boulder is removed (0..1).
        static constexpr float SHRINK_REMOVE_AGE = 0.5f;

        Boulder()
            : Base(Type::Boulder, Utils::randomInteger(FRAME_FIRST, FRAME_LAST)) {
            addTrait(Trait::Pushable);
            addTrait(Trait::Slippery);
        }

        static bool isBoulderTexture(int tex) {
            return tex >= FRAME_FIRST && tex <= FRAME_LAST;
        }

        static bool isZohalMarked(const Base& ent) {
            return ent.getType() == Type::Boulder
                && (ent.spawnCredit == WAVE_RELEASE
                    || ent.spawnCredit == WAVE_LAID
                    || ent.spawnCredit == WAVE_SHRINK);
        }

        static bool isZohalReleaseWaving(const Base& ent) {
            return ent.getType() == Type::Boulder && ent.spawnCredit == WAVE_RELEASE;
        }

        static bool isZohalShrinkWaving(const Base& ent) {
            return ent.getType() == Type::Boulder && ent.spawnCredit == WAVE_SHRINK;
        }

        static bool isZohalWaving(const Base& ent) {
            return isZohalReleaseWaving(ent) || isZohalShrinkWaving(ent);
        }

        static void startZohalReleaseWave(Base& ent, int startFrame) {
            ent.spawnCredit = WAVE_RELEASE;
            ent.targetIndex = startFrame;
        }

        static void startZohalShrinkWave(Base& ent, int startFrame) {
            ent.spawnCredit = WAVE_SHRINK;
            ent.targetIndex = startFrame;
        }

        static void markZohalLaid(Base& ent) {
            ent.spawnCredit = WAVE_LAID;
            ent.targetIndex = -1;
        }
    };
}
