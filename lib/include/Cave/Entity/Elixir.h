#pragma once
#include <vector>
#include "Cave/Entity/Base.h"
#include "Cave/Entity/Type.h"
#include "Utils/Counter.h"

namespace Cave::Entity {

    /**
     * @class Elixir
     * @brief Pink liquid column. Body tiles stay solid; exposed surface strips are
     * passable (covered under occupants like water) and drawn as an overlay.
     * Body gets the soft color wave with other cave FX. Surface strips restamp
     * after distort waves, then receive only the elixir color-wave pass.
     */
    class Elixir : public Base {
    public:
        static constexpr int BODY_FRAME = 2308;
        static constexpr int SURFACE_BASE = 2309;
        static constexpr int SURFACE_COUNT = 8;

        Elixir()
            : Base(Type::Elixir, BODY_FRAME) {
            addTrait(Trait::Static);
        }

        /// @brief Synced surface frame (same TickCounter cadence as Water / Amoeba).
        static int syncedSurfaceFrame() {
            return SURFACE_BASE + Utils::TickCounter(SURFACE_COUNT).tickCount();
        }

        static std::vector<int> getSurfaceFrames() {
            std::vector<int> frames;
            frames.reserve(SURFACE_COUNT);
            for (int i = 0; i < SURFACE_COUNT; ++i)
                frames.push_back(SURFACE_BASE + i);
            return frames;
        }

        static bool isElixirTexture(int tex) {
            if (tex == BODY_FRAME) return true;
            return tex >= SURFACE_BASE && tex < SURFACE_BASE + SURFACE_COUNT;
        }
    };
}
