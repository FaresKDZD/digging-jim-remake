#pragma once
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Type.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Sand
     * @brief Diggable fallable ground. Slippery (fallables slide off) and
     * water-loggable so piles can drift through water. Frames in sand.png are
     * random variants, not an animation loop. Shares the Sand palette slot with Stone.
     */
    class Sand : public Base {
    public:
        static constexpr int FRAME_BASE = 2373;
        static constexpr int FRAME_COUNT = 8;

        struct VariantOption {
            const char* label;
            Type type;
        };

        /// @brief Shared Sand palette slot: Sand + Stone.
        static constexpr VariantOption VARIANTS[] = {
            { "Sand", Type::Sand },
            { "Stone", Type::Stone },
        };

        Sand()
            : Base(Type::Sand, Utils::randomInteger(FRAME_BASE, FRAME_BASE + FRAME_COUNT - 1)) {
            // No Static — must reach updateFallableEntity to fall.
            addTrait(Trait::Free);
            addTrait(Trait::Traversable);
            addTrait(Trait::Slippery);
        }

        static bool isSandTexture(int tex) {
            return tex >= FRAME_BASE && tex < FRAME_BASE + FRAME_COUNT;
        }
    };
}
