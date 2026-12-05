#pragma once
#include <algorithm>
#include <vector>
#include "Cave/Entity/Base.h"
#include "Utils/Random.h"

namespace Cave::Entity {

    /**
     * @class Well
     * @brief Animated well that summons monsters from inside its tile.
     * Spawned monsters are underlaid under the well and slide out into a
     * cardinal empty neighbour. Stable ground (nothing slips off).
     * Destroyed by explosions. Spawn type and rate are packed into targetIndex;
     * cap (max alive from this well) lives in extra.
     */
    class Well : public Base {
    public:
        static constexpr int FRAME_BASE = 680;
        static constexpr int FRAME_COUNT = 8;
        static constexpr int RATE_MAX_HUNDREDTHS = 500;
        static constexpr int RATE_TICK_THRESHOLD = 800;
        static constexpr int CAP_MIN = 1;
        static constexpr int CAP_MAX = 9999;
        static constexpr int CAP_DEFAULT = 9999;

        Well()
            : Base(Type::Well, Animation{ getFrames(), Utils::randomInteger(0, FRAME_COUNT - 1) }) {
            targetIndex = pack(Type::Protozo, 1.f);
            extra = CAP_DEFAULT;
        }

        static int pack(Type monster, float ratePerSec) {
            if (!isSummonable(monster)) monster = Type::Protozo;
            int hundredths = static_cast<int>(ratePerSec * 100.f + (ratePerSec >= 0.f ? 0.5f : -0.5f));
            hundredths = std::clamp(hundredths, 0, RATE_MAX_HUNDREDTHS);
            return (hundredths << 16) | static_cast<int>(monster);
        }

        static Type unpackMonster(int packed) {
            Type t = static_cast<Type>(packed & 0xFFFF);
            return isSummonable(t) ? t : Type::Protozo;
        }

        static int unpackRateHundredths(int packed) {
            return std::clamp((packed >> 16) & 0xFFFF, 0, RATE_MAX_HUNDREDTHS);
        }

        static float unpackRate(int packed) {
            return unpackRateHundredths(packed) / 100.f;
        }

        static int clampCap(int cap) {
            return std::clamp(cap, CAP_MIN, CAP_MAX);
        }

        static int getCap(const Base& ent) {
            return ent.extra > 0 ? clampCap(ent.extra) : CAP_DEFAULT;
        }

        static void setCap(Base& ent, int cap) {
            ent.extra = clampCap(cap);
        }

        static bool isSummonable(Type t) {
            switch (t) {
            case Type::Protozo:
            case Type::CaveGull:
            case Type::Eater:
            case Type::Aggressor:
            case Type::Cilia:
            case Type::Spinner:
            case Type::BoulderEater:
            case Type::Tetrapus:
            case Type::Binocule:
            case Type::Creep:
            case Type::Sludg:
            case Type::SaturatedSludg:
            case Type::Glutton:
            case Type::Pyram:
            case Type::Blob:
            case Type::Mole:
            case Type::Angel:
            case Type::GallopQueen:
            case Type::Gallop:
            case Type::PegulNormo:
            case Type::PegulFatto:
            case Type::PegulTallo:
            case Type::PegulBieye:
            case Type::PegulTrieye:
            case Type::Fusion1:
            case Type::Fusion2:
            case Type::Fusion3:
            case Type::Fusion4:
            case Type::Fusion5:
            case Type::Pyrozo:
            case Type::PyrozoExtinguished:
            case Type::Hellgull:
            case Type::Charia:
            case Type::Predator:
            case Type::Plankton:
            case Type::Macow:
            case Type::Caterpillar:
            case Type::Butterfly:
            case Type::Jelly:
            case Type::Mimic:
            case Type::Shade:
            case Type::Grouper:
            case Type::Genom:
            case Type::Compressor:
            case Type::HiveMatriarch:
            case Type::HiveLarva:
            case Type::HiveServant:
            case Type::HiveCollector:
            case Type::HiveHunter:
            case Type::HiveBuilder:
            case Type::HiveGuard:
            case Type::HiveDigger:
            case Type::Fish:
            case Type::Coral:
            case Type::Parasite:
            case Type::Agent:
            case Type::RoseFly:
            case Type::Puppeteer:
            case Type::Squipus:
            case Type::Patrol:
            case Type::Quasar:
            case Type::Sentinel:
            case Type::Viro:
            case Type::Shelled:
            case Type::Yeti:
            case Type::Sleeper:
            case Type::SnowStorm:
            case Type::Soul:
            case Type::Funnel:
            case Type::Mesmer:
            case Type::Zohal:
            case Type::Molder:
            case Type::Radiozo:
            case Type::HeavenGull:
            case Type::Hydran:
            case Type::Buoya:
                return true;
            default:
                return false;
            }
        }

        struct SummonOption {
            const char* label;
            Type type;
        };

        static constexpr SummonOption SUMMON_OPTIONS[] = {
            { "Protozo", Type::Protozo },
            { "Cave Gull", Type::CaveGull },
            { "Diamond Eater", Type::Eater },
            { "Aggressor", Type::Aggressor },
            { "Cilia", Type::Cilia },
            { "Spinner", Type::Spinner },
            { "Boulder Eater", Type::BoulderEater },
            { "Tetrapus", Type::Tetrapus },
            { "Binocule", Type::Binocule },
            { "Creep", Type::Creep },
            { "Sludg", Type::Sludg },
            { "Saturated Sludg", Type::SaturatedSludg },
            { "Glutton", Type::Glutton },
            { "Pyram", Type::Pyram },
            { "Blob", Type::Blob },
            { "Mole", Type::Mole },
            { "Angel", Type::Angel },
            { "Gallop Queen", Type::GallopQueen },
            { "Gallop", Type::Gallop },
            { "Pegul Normo", Type::PegulNormo },
            { "Pegul Fatto", Type::PegulFatto },
            { "Pegul Tallo", Type::PegulTallo },
            { "Pegul Bieye", Type::PegulBieye },
            { "Pegul Trieye", Type::PegulTrieye },
            { "Fusion 1", Type::Fusion1 },
            { "Fusion 2", Type::Fusion2 },
            { "Fusion 3", Type::Fusion3 },
            { "Fusion 4", Type::Fusion4 },
            { "Fusion 5", Type::Fusion5 },
            { "Pyrozo", Type::Pyrozo },
            { "Hellgull", Type::Hellgull },
            { "Charia", Type::Charia },
            { "Extinguished Pyrozo", Type::PyrozoExtinguished },
            { "Predator", Type::Predator },
            { "Plankton", Type::Plankton },
            { "Macow", Type::Macow },
            { "Caterpillar", Type::Caterpillar },
            { "Butterfly", Type::Butterfly },
            { "Jelly", Type::Jelly },
            { "Mimic", Type::Mimic },
            { "Shade", Type::Shade },
            { "Grouper", Type::Grouper },
            { "Genom", Type::Genom },
            { "Compressor", Type::Compressor },
            { "Hive Matriarch", Type::HiveMatriarch },
            { "Hive Larva", Type::HiveLarva },
            { "Hive Servant", Type::HiveServant },
            { "Hive Collector", Type::HiveCollector },
            { "Hive Hunter", Type::HiveHunter },
            { "Hive Builder", Type::HiveBuilder },
            { "Hive Guard", Type::HiveGuard },
            { "Hive Digger", Type::HiveDigger },
            { "Fish", Type::Fish },
            { "Coral", Type::Coral },
            { "Parasite", Type::Parasite },
            { "Agent", Type::Agent },
            { "Rose Fly", Type::RoseFly },
            { "Puppeteer", Type::Puppeteer },
            { "Squipus", Type::Squipus },
            { "Patrol", Type::Patrol },
            { "Quasar", Type::Quasar },
            { "Sentinel", Type::Sentinel },
            { "Viro", Type::Viro },
            { "Shelled", Type::Shelled },
            { "Yeti", Type::Yeti },
            { "Sleeper", Type::Sleeper },
            { "Snow Storm", Type::SnowStorm },
            { "Soul", Type::Soul },
            { "Funnel", Type::Funnel },
            { "Mesmer", Type::Mesmer },
            { "Zohal", Type::Zohal },
            { "Molder", Type::Molder },
            { "Radiozo", Type::Radiozo },
            { "Heaven Gull", Type::HeavenGull },
            { "Hydran", Type::Hydran },
            { "Buoya", Type::Buoya },
        };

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
