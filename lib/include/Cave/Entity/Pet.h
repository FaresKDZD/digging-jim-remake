#pragma once
#include <cmath>
#include <vector>
#include <SFML/Graphics/Color.hpp>
#include "Cave/Entity/Animation.h"
#include "Cave/Entity/Base.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Pet
     * @brief Friendly companion. Not a monster. Follows Jim in a 9x9 stay zone,
     * jelly-wanders inside it, paths around Jim when blocked, bodyguards against
     * nearby hunters, and can self-destruct to clear a stuck boulder without hitting Jim.
     * Uses Jimlin underwater breath (same overlay); flees to air in the last 2s and dies
     * if breath runs out. Collectible / placeable; monsters that hunt Jim also hunt the Pet.
     * Hue/sat look in spawnCredit (Fish-style).
     */
    class Pet : public Base {
    public:
        static constexpr int FRAME_BASE = 2444;
        static constexpr int FRAME_COUNT = 8;

        /// @brief Chebyshev radius for the 9x9 stay box around Jim (|dx|,|dy| <= 4).
        static constexpr int STAY_RADIUS = 4;
        /// @brief Pause between roam goals (~1s at 8 game ticks/sec).
        static constexpr int HOLD_TICKS = 8;
        /// @brief Bodyguard: react to monsters within this Chebyshev range of Jim.
        static constexpr int THREAT_RADIUS = 8;

        /// @brief High bit marks a packed hue/sat look (same layout as Fish).
        static constexpr int LOOK_VALID = 1 << 31;

        Pet()
            : Base(Type::Pet, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            addTrait(Trait::Reactive);
            // Traversable so Space-collect can target the cell (walk-in blocked in Jim).
            addTrait(Trait::Traversable);
            spawnCredit = randomLook();
        }

        explicit Pet(int look)
            : Base(Type::Pet, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            addTrait(Trait::Crushable);
            addTrait(Trait::Reactive);
            addTrait(Trait::Traversable);
            spawnCredit = hasLookBits(look) ? look : randomLook();
        }

        static bool hasLookBits(int look) {
            return (look & LOOK_VALID) != 0;
        }

        static bool hasLook(const Base& entity) {
            return hasLookBits(entity.spawnCredit);
        }

        static int hue(int look) { return look & 0xFF; }

        static int satByte(int look) {
            return static_cast<int>(((static_cast<unsigned>(look) >> 18) & 0x3F) << 2);
        }

        static float saturation(int look) {
            return 0.125f + (static_cast<float>(satByte(look)) / 255.f) * 0.875f;
        }

        static int satByteFromSaturation(float s) {
            if (s < 0.125f) s = 0.125f;
            if (s > 1.f) s = 1.f;
            return static_cast<int>((s - 0.125f) / 0.875f * 255.f + 0.5f);
        }

        static int packLook(int hueV, int satV) {
            return LOOK_VALID
                | (hueV & 0xFF)
                | (((satV >> 2) & 0x3F) << 18);
        }

        static int randomLook() {
            return packLook(Utils::randomInteger(0, 255), Utils::randomInteger(0, 255));
        }

        static int enforceLook(int hueV, int satV) {
            return packLook(hueV & 0xFF, satV & 0xFF);
        }

        static sf::Color tintFromLook(int look) {
            const float h = static_cast<float>(hue(look)) * (360.f / 256.f);
            const float s = saturation(look);
            constexpr float v = 1.f;
            const float c = v * s;
            const float x = c * (1.f - std::fabs(std::fmod(h / 60.f, 2.f) - 1.f));
            const float m = v - c;
            float r = 0.f, g = 0.f, b = 0.f;
            if (h < 60.f) { r = c; g = x; }
            else if (h < 120.f) { r = x; g = c; }
            else if (h < 180.f) { g = c; b = x; }
            else if (h < 240.f) { g = x; b = c; }
            else if (h < 300.f) { r = x; b = c; }
            else { r = c; b = x; }
            return sf::Color(
                static_cast<std::uint8_t>((r + m) * 255.f + 0.5f),
                static_cast<std::uint8_t>((g + m) * 255.f + 0.5f),
                static_cast<std::uint8_t>((b + m) * 255.f + 0.5f));
        }

        /// @brief Alpha ~30/255 ? tint.frag Pet light-protect curve (skips more light greys than Fish).
        static sf::Color spriteTint(int look) {
            sf::Color c = tintFromLook(look);
            c.a = 30;
            return c;
        }

        static bool isPetTexture(int tex) {
            return tex >= FRAME_BASE && tex < FRAME_BASE + FRAME_COUNT;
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
