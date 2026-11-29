#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Direction.h"
#include "Utils/Counter.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Soul
     * @brief Harmless wanderer that forms in place of elixir surface tiles.
     * While on its birth cell (forming or stuck formed): solid body underlay,
     * soul sprite, and surface strip overlay for continuum. Leaving restores
     * surface elixir. Free-roaming formed Souls match other monsters for
     * surface-strip rules. Roams like Jelly but does not kill Jim or Jimlins.
     */
    class Soul : public Base {
    public:
        static constexpr int FORM_BASE = 2317;
        static constexpr int FORM_COUNT = 10;
        /// @brief 10 form frames over 10 game ticks (1.25s at 8 ticks/sec).
        static constexpr int FORM_TICKS = FORM_COUNT;

        static constexpr int FRAME_BASE = 2327;
        static constexpr int FRAME_COUNT = 8;
        /// @brief Hold time after arriving (~0.2s at 8 game ticks/sec), same as Jelly.
        static constexpr int HOLD_TICKS = 2;
        /// @brief Ticks after form finishes before a Molder may convert (~0.5s at 8 ticks/sec).
        /// dutyTicks stores age since fully formed (capped at MATURE_TICKS).
        static constexpr int MATURE_TICKS = 4;

        /// @brief Chance per surface elixir tick to spawn a forming Soul above (0–1000).
        static constexpr int SPAWN_CHANCE = 4;

        static constexpr int MODE_IDLE = 0;
        static constexpr int MODE_FORMING = 1;

        struct VariantOption {
            const char* label;
            Type type;
        };

        /// @brief Shared Soul palette slot: Soul + Soul Bullet.
        static constexpr VariantOption VARIANTS[] = {
            { "Soul", Type::Soul },
            { "Soul Bullet", Type::SoulBullet },
        };

        explicit Soul(bool forming = false)
            : Base(Type::Soul, forming ? formAnimation() : idleAnimation()) {
            // Not Crushable ? fallables settle on Souls instead of detonating them.
            direction = Cave::Entity::getRandomDirection();
            if (forming) {
                spawnCredit = MODE_FORMING;
                dutyTicks = 0;
            }
            else {
                dutyTicks = MATURE_TICKS;
            }
        }

        static bool isForming(const Base& ent) {
            return ent.getType() == Type::Soul && ent.spawnCredit == MODE_FORMING;
        }

        /// @brief True once the Soul has been fully formed for MATURE_TICKS.
        static bool isMature(const Base& ent) {
            return ent.getType() == Type::Soul
                && ent.spawnCredit != MODE_FORMING
                && ent.dutyTicks >= MATURE_TICKS;
        }

        /// @brief True while still occupying the elixir cell it formed from (homeIndex).
        static bool isOnBirthCell(const Base& ent, int index) {
            return ent.getType() == Type::Soul && ent.homeIndex == index;
        }

        static bool isSoulTexture(int tex) {
            return (tex >= FORM_BASE && tex < FORM_BASE + FORM_COUNT)
                || (tex >= FRAME_BASE && tex < FRAME_BASE + FRAME_COUNT);
        }

        static Animation idleAnimation() {
            return Animation{ getIdleFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) };
        }

        static Animation formAnimation() {
            // Stretch FORM_COUNT sheet frames across FORM_TICKS updates (1:1).
            std::vector<int> frames;
            frames.reserve(FORM_TICKS);
            for (int t = 0; t < FORM_TICKS; ++t) {
                int src = 0;
                if (FORM_COUNT > 1 && FORM_TICKS > 1)
                    src = t * (FORM_COUNT - 1) / (FORM_TICKS - 1);
                frames.push_back(FORM_BASE + src);
            }
            return Animation{ std::move(frames), 0 };
        }

    private:
        static std::vector<int> getIdleFrames() {
            std::vector<int> frames;
            frames.reserve(FRAME_COUNT);
            for (int i = 0; i < FRAME_COUNT; ++i)
                frames.push_back(FRAME_BASE + i);
            return frames;
        }
    };
}
