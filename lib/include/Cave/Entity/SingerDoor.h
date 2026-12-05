#pragma once
#include <vector>
#include "Cave/Entity/Base.h"

namespace Cave::Entity {

    /**
     * @brief Indestructible metal-like door. Holds the first singer_door frame.
     * Shares the palette slot with Singer and Singer Block.
     */
    class SingerDoor : public Base {
    public:
        static constexpr int FRAME_BASE = 2477;
        static constexpr int FRAME_COUNT = 8;

        SingerDoor()
            : Base(Type::SingerDoor, Animation{ { FRAME_BASE }, 0 }) {
            addTrait(Trait::Indestructible);
            addTrait(Trait::Immutable);
            addTrait(Trait::Slippery);
        }

        static std::vector<int> openFrames() {
            std::vector<int> out;
            out.reserve(FRAME_COUNT);
            for (int i = 0; i < FRAME_COUNT; ++i)
                out.push_back(FRAME_BASE + i);
            return out;
        }

        static Animation openAnimation() { return Animation{ openFrames(), 0 }; }

        struct VariantOption {
            const char* label;
            Type type;
        };

        static constexpr VariantOption VARIANTS[] = {
            { "Singer Door", Type::SingerDoor },
            { "Singer", Type::Singer },
            { "Singer Block", Type::SingerBlock },
        };
    };
}
