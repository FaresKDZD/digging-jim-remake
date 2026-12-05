#pragma once

namespace Cave::Entity {

    /**
     * @enum Type
     * @brief Represents a type of entity.
     */
    enum class Type {
        NoType,
        Dirt,
        Diamond,
        FragileDiamond,
        BreakingFragileDiamond,
        HollowDiamond,
        TimeBomb,
        Ruby,
        Ore,
        OreTransformation,
        Eater,
        Protozo,
        Cilia,
        Aggressor,
        CaveGull,
        CaveGullExplosion,
        Spinner,
        BoulderEater,
        Tetrapus,
        Binocule,
        Creep,
        Sludg,
        SaturatedSludg,
        Glutton,
        Pyram,
        Puffer,
        PufferBody,
        Blob,
        Portal,
        Mole,
        Fan,
        Angel,
        Charger,
        ChargerBody,
        Well,
        Chum,
        GallopQueen,
        GallopEgg,
        GallopEggPop,
        Gallop,
        PegulNormo,
        PegulFatto,
        PegulTallo,
        PegulBieye,
        PegulTrieye,
        Fusion1,
        Fusion2,
        Fusion3,
        Fusion4,
        Fusion5,
        Gate,
        Boulder,
        MagicBoulder,
        Wall,
        HorizontalWall,
        HorizontalWallPlaceholder,
        VerticalWall,
        VerticalWallPlaceholder,
        MagicWallInactive,
        MagicWallActive,
        MagicWallUsed,
        SolidWall,
        SolidTubeLeft,
        TubeLeft,
        SolidTubeRight,
        TubeRight,
        SolidTubeDown,
        TubeDown,
        SolidTubeUp,
        TubeUp,
        SolidTubeHorizontal,
        TubeHorizontal,
        SolidTubeVertical,
        TubeVertical,
        TubeCross,
        Explosion,
        TNT,
        Bomb,
        Amoeba,
        Plasma,
        StartDoor,
        StartDoorOpen,
        Jim,
        ExitDoor,
        ExitDoorOpen,
        ExitDoorOpening,
        ExitDoorComplete,
        ExitDoorFinished,
        Detonator,
        DetonatorTriggered,
        DetonatorUsed,
        Space,
        Chaos,
        ChaosExplosion,
        JimlinShipInactive,
        JimlinShipActive,
        Jimlin1,
        Jimlin2,
        Jimlin3,
        JimlinBlock,
        Jimlin4,
        JimlinKing,
        PrivateGate,
        VaultButton,
        KingShipInactive,
        KingShipActive,
        Singularity,
        Ostia,
        Murus,
        Tera,
        Vitus,
        Adama,
        Terminus,
        Initia,
        Nihilus,
        SingularityExplosion,
        JimlinDock,
        Magma,
        HotBoulder,
        HotBoulderCracked,
        Lava,
        Fire,
        Fireball,
        Pyrozo,
        PyrozoExtinguished,
        Hellgull,
        Charia,
        ObsidianWall,
        ObsidianWallCracked,
        Worm,
        WormBody,
        HotBoulderEater,
        Pyrobe,
        Predator,
        Plankton,
        Macow,
        MacowEgg,
        MacowEggHatch,
        MacowEggCook,
        MacowEggCooked,
        Moss,
        Caterpillar,
        CaterpillarChrysalize,
        Chrysalis,
        ButterflyRelease,
        Butterfly,
        Jelly,
        MossyBoulder,
        TrapEmpty,
        TrapFilling,
        TrapFull,
        TrapOpen,
        Mimic,
        MimicTurn,
        Shade,
        Grouper,
        Genom,
        GenomEgg,
        Landmine,
        Compressor,
        HiveMatriarch,
        HiveLarva,
        HiveWall,
        HiveMatriarchWall,
        HiveNurseryWall,
        HiveServant,
        HiveCollector,
        HiveHunter,
        HiveBuilder,
        HiveGuard,
        HiveDigger,
        HiveTurn,
        HiveStorageWall,
        HiveHunterBubble,
        HiveLivingWall,
        Water,
        Fish,
        Coral,
        CoralBud,
        Parasite,
        Lock,
        Key,
        Gravel,
        PyrozoExplosion,
        Spinel,
        Hourglass,
        Emerald,
        Lapis,
        Agent,
        Rose,
        RoseFly,
        PlantExplosion,
        Puppeteer,
        Squipus,
        Buildit,
        Patrol,
        Quasar,
        Sentinel,
        Viro,
        ViroExplosion,
        Shelled,
        Snow,
        SnowBoulder,
        Yeti,
        Sleeper,
        SnowStorm,
        Nebula,
        NebulaRegen,
        Elixir,
        Soul,
        Funnel,
        FunnelCrazed,
        Mesmer,
        Paragon,
        Zohal,
        Sand,
        Molder,
        SoulBullet,
        Radiozo,
        SoulBulletExplosion,
        HeavenGull,
        Hydran,
        Shale,
        Buoya,
        Pet,
        Stone,
        Flipflop,
        Questo,
        SingerDoor,
        Singer,
        SingerBlock,
    };

    inline bool isSingerSlotType(Type type) {
        return type == Type::SingerDoor || type == Type::Singer || type == Type::SingerBlock;
    }

    inline bool isLandmine(Type type) {
        return type == Type::Landmine;
    }

    inline bool isBoulder(Type type) {
        return type == Type::Boulder || type == Type::MossyBoulder
            || type == Type::SnowBoulder;
    }

    inline bool isTrap(Type type) {
        return type == Type::TrapEmpty || type == Type::TrapFilling || type == Type::TrapFull;
    }

    inline bool isHotBoulder(Type type) {
        return type == Type::HotBoulder || type == Type::HotBoulderCracked;
    }

    inline bool isBoulderEater(Type type) {
        return type == Type::BoulderEater || type == Type::HotBoulderEater;
    }

    inline bool isObsidianWall(Type type) {
        return type == Type::ObsidianWall || type == Type::ObsidianWallCracked;
    }

    inline bool isWorm(Type type) {
        return type == Type::Worm || type == Type::WormBody;
    }

    inline bool isDirtLike(Type type) {
        return type == Type::Dirt || type == Type::Chum || type == Type::Magma
            || type == Type::Moss || type == Type::Snow || type == Type::Nebula
            || type == Type::NebulaRegen || type == Type::Sand || type == Type::Shale;
    }

    /// @brief Diggable ground amoeba may replace when growing (plus Empty/Space/Water).
    inline bool isAmoebaConsumable(Type type) {
        return type == Type::Dirt || type == Type::Sand || type == Type::Snow
            || type == Type::Magma || type == Type::Moss || type == Type::Nebula
            || type == Type::NebulaRegen || type == Type::Chum || type == Type::Gravel
            || type == Type::Shale;
    }

    inline bool isMacowEgg(Type type) {
        return type == Type::MacowEgg || type == Type::MacowEggCooked;
    }

    inline bool isMacowFood(Type type) {
        return type == Type::Plankton;
    }

    inline bool isMacowNestSupport(Type type) {
        return type == Type::Dirt || type == Type::Moss
            || type == Type::SolidWall || type == Type::Magma;
    }

    inline bool isLavaImmune(Type type) {
        return type == Type::Pyrozo || type == Type::PyrozoExtinguished
            || type == Type::Hellgull || type == Type::Charia
            || type == Type::Worm || type == Type::WormBody;
    }

    /// @brief Monsters that do not drown after prolonged time in water.
    inline bool isWaterDrownImmune(Type type) {
        switch (type) {
        case Type::Fish:
        case Type::Coral:
        case Type::CoralBud:
        case Type::Hydran:
        case Type::Buoya:
        case Type::Squipus:
        case Type::Angel:
        case Type::Chaos:
        case Type::Charger:
        case Type::ChargerBody:
        case Type::Puffer:
        case Type::PufferBody:
        case Type::FunnelCrazed:
        case Type::Soul:
        case Type::SoulBullet:
            return true;
        default:
            return false;
        }
    }

    inline bool isFireImmune(Type type) {
        return type == Type::Chaos || type == Type::Pyrozo || type == Type::PyrozoExtinguished
            || type == Type::Hellgull || type == Type::Charia
            || type == Type::Worm || type == Type::WormBody;
    }

    inline bool isPegul(Type type) {
        switch (type) {
        case Type::PegulNormo:
        case Type::PegulFatto:
        case Type::PegulTallo:
        case Type::PegulBieye:
        case Type::PegulTrieye:
            return true;
        default:
            return false;
        }
    }

    inline bool isPyrozoVariant(Type type) {
        return type == Type::Pyrozo || type == Type::PyrozoExtinguished;
    }

    inline bool isFusion(Type type) {
        switch (type) {
        case Type::Fusion1:
        case Type::Fusion2:
        case Type::Fusion3:
        case Type::Fusion4:
        case Type::Fusion5:
            return true;
        default:
            return false;
        }
    }

    inline bool isGate(Type type) {
        return type == Type::Gate;
    }

    inline bool isGateVariant(Type type) {
        return type == Type::Gate || type == Type::PrivateGate;
    }

    inline bool isJimlinBlockVariant(Type type) {
        return type == Type::JimlinBlock || type == Type::VaultButton || type == Type::JimlinDock;
    }

    inline bool isAngelVariant(Type type) {
        return type == Type::Angel || type == Type::Chaos;
    }

    inline bool isSoulVariant(Type type) {
        return type == Type::Soul || type == Type::SoulBullet;
    }

    inline bool isDirtVariant(Type type) {
        return type == Type::Dirt;
    }

    inline bool isMossVariant(Type type) {
        return type == Type::Moss || type == Type::Rose;
    }

    /// @brief Sand palette slot contents (Sand + Stone).
    inline bool isSandVariant(Type type) {
        return type == Type::Sand || type == Type::Stone;
    }

    inline bool isCosmic(Type type) {
        switch (type) {
        case Type::Singularity:
        case Type::Ostia:
        case Type::Murus:
        case Type::Tera:
        case Type::Vitus:
        case Type::Adama:
        case Type::Terminus:
        case Type::Initia:
        case Type::Nihilus:
            return true;
        default:
            return false;
        }
    }

    inline bool isSpaceSlotType(Type type) {
        return type == Type::Space || isCosmic(type);
    }

    inline bool isMonster(Type type) {
        switch (type) {
        case Type::Eater:
        case Type::Protozo:
        case Type::Cilia:
        case Type::Aggressor:
        case Type::CaveGull:
        case Type::Spinner:
        case Type::BoulderEater:
        case Type::HotBoulderEater:
        case Type::Tetrapus:
        case Type::Binocule:
        case Type::Creep:
        case Type::Sludg:
        case Type::SaturatedSludg:
        case Type::Glutton:
        case Type::Pyram:
        case Type::Puffer:
        case Type::PufferBody:
        case Type::Blob:
        case Type::Mole:
        case Type::Angel:
        case Type::Charger:
        case Type::ChargerBody:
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
        case Type::Chaos:
        case Type::Singularity:
        case Type::Ostia:
        case Type::Murus:
        case Type::Tera:
        case Type::Vitus:
        case Type::Adama:
        case Type::Terminus:
        case Type::Initia:
        case Type::Nihilus:
        case Type::Pyrozo:
        case Type::PyrozoExtinguished:
        case Type::Hellgull:
        case Type::Charia:
        case Type::Worm:
        case Type::WormBody:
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
        case Type::HiveTurn:
        case Type::Fish:
        case Type::Coral:
        case Type::CoralBud:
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
        case Type::Funnel:
        case Type::FunnelCrazed:
        case Type::Mesmer:
        case Type::Zohal:
        case Type::Molder:
        case Type::SoulBullet:
        case Type::Radiozo:
        case Type::HeavenGull:
        case Type::Hydran:
        case Type::Buoya:
            return true;
        default:
            return false;
        }
    }

    inline bool isHiveJob(Type type) {
        switch (type) {
        case Type::HiveServant:
        case Type::HiveCollector:
        case Type::HiveHunter:
        case Type::HiveBuilder:
        case Type::HiveGuard:
        case Type::HiveDigger:
            return true;
        default:
            return false;
        }
    }

    inline bool isHiveCreature(Type type) {
        return type == Type::HiveMatriarch || type == Type::HiveLarva || isHiveJob(type);
    }

    inline bool isHiveBuilding(Type type) {
        return type == Type::HiveWall
            || type == Type::HiveMatriarchWall
            || type == Type::HiveNurseryWall
            || type == Type::HiveStorageWall
            || type == Type::HiveLivingWall;
    }

    /// @brief Jobs that park overflow members in the living room (everyone except Guard).
    inline bool isHiveLivingJob(Type type) {
        switch (type) {
        case Type::HiveServant:
        case Type::HiveCollector:
        case Type::HiveHunter:
        case Type::HiveBuilder:
        case Type::HiveDigger:
            return true;
        default:
            return false;
        }
    }

    /// @brief Monsters a Hive Hunter may bubble (excludes bosses / hive / etc.).
    inline bool isHiveHuntPrey(Type type) {
        if (!isMonster(type)) return false;
        if (isHiveCreature(type) || type == Type::HiveTurn) return false;
        switch (type) {
        case Type::Angel:
        case Type::Chaos:
        case Type::Predator:
        case Type::Worm:
        case Type::WormBody:
        case Type::Puffer:
        case Type::PufferBody:
        case Type::Charger:
        case Type::ChargerBody:
            return false;
        default:
            return true;
        }
    }

    /// @brief Monsters an empty trap can capture.
    inline bool isTrapCapturable(Type type) {
        // Soul is not a combat monster, but empty traps still catch it.
        if (type == Type::Soul) return true;
        if (!isMonster(type)) return false;
        switch (type) {
        case Type::FunnelCrazed:
        case Type::Angel:
        case Type::Chaos:
        case Type::Charger:
        case Type::ChargerBody:
        case Type::Worm:
        case Type::WormBody:
        case Type::Singularity:
        case Type::Ostia:
        case Type::Murus:
        case Type::Tera:
        case Type::Vitus:
        case Type::Adama:
        case Type::Terminus:
        case Type::Initia:
        case Type::Nihilus:
            return false;
        default:
            return !isCosmic(type);
        }
    }

    inline bool isMagicWall(Type type) {
        switch (type) {
        case Type::MagicWallInactive:
        case Type::MagicWallActive:
        case Type::MagicWallUsed:
            return true;
        default:
            return false;
        }
    }

    inline bool isJimlinShip(Type type) {
        return type == Type::JimlinShipInactive || type == Type::JimlinShipActive
            || type == Type::KingShipInactive || type == Type::KingShipActive;
    }

    inline bool isParkedJimlinShip(Type type) {
        return type == Type::JimlinShipInactive || type == Type::KingShipInactive;
    }

    inline bool isActiveJimlinShip(Type type) {
        return type == Type::JimlinShipActive || type == Type::KingShipActive;
    }

    inline bool isJimlinShipVariant(Type type) {
        return type == Type::JimlinShipInactive || type == Type::KingShipInactive;
    }

    inline bool isJimlin(Type type) {
        return type == Type::Jimlin1 || type == Type::Jimlin2 || type == Type::Jimlin3
            || type == Type::Jimlin4 || type == Type::JimlinKing;
    }

    /// @brief Jimlin palette slot contents (Jimlin variants + Pet).
    inline bool isJimlinSlotType(Type type) {
        return isJimlin(type) || type == Type::Pet;
    }

    inline bool isDiamondTile(Type type) {
        return type == Type::Diamond
            || type == Type::FragileDiamond
            || type == Type::HollowDiamond
            || type == Type::Paragon;
    }

    /// @brief Atlas frames for Diamond / Fragile / Breaking / Hollow / Paragon,
    /// Granite Ore / Ore melt, and CaveGullExplosion (diamond-form burst) ?
    /// flag cave-hue absolute-shift (blue pivot would leave these unchanged).
    inline bool isDiamondSpriteTexture(int tex) {
        return (tex >= 16 && tex <= 40)
            || (tex >= 275 && tex <= 282)
            || (tex >= 963 && tex <= 966);
    }

    /// @brief Blast tiles that expose elixir surface when sitting above elixir body.
    inline bool isExplosionTile(Type type) {
        switch (type) {
        case Type::Explosion:
        case Type::CaveGullExplosion:
        case Type::ChaosExplosion:
        case Type::SoulBulletExplosion:
        case Type::PyrozoExplosion:
        case Type::ViroExplosion:
        case Type::SingularityExplosion:
        case Type::PlantExplosion:
            return true;
        default:
            return false;
        }
    }

    /// @brief Spinel / Hourglass / Emerald / Lapis ? fallable, collectible, not inventory or score gems.
    inline bool isBonusCollectible(Type type) {
        return type == Type::Spinel
            || type == Type::Hourglass
            || type == Type::Emerald
            || type == Type::Lapis;
    }

    /// @brief Fall / land SFX shared with diamonds (not boulder Drop/Land).
    inline bool usesDiamondImpactSound(Type type) {
        return type == Type::Diamond
            || type == Type::FragileDiamond
            || type == Type::HollowDiamond
            || type == Type::Paragon
            || type == Type::Ruby
            || type == Type::Pyrobe
            || type == Type::Key
            || isBonusCollectible(type);
    }

    inline bool isPlayer(Type type) {
        return type == Type::Jim || isActiveJimlinShip(type);
    }

    inline bool isHuntTarget(Type type) {
        return isPlayer(type) || isJimlin(type) || type == Type::Pet;
    }

    /// @brief Prey Hive Guards chase in their 7x7 detect box (Jim / Jimlins / Predator).
    inline bool isHiveGuardPrey(Type type) {
        return isHuntTarget(type) || type == Type::Predator;
    }

    inline bool isExitDoor(Type type) {
        switch (type) {
        case Type::ExitDoor:
        case Type::ExitDoorOpen:
        case Type::ExitDoorOpening:
        case Type::ExitDoorComplete:
        case Type::ExitDoorFinished:
            return true;
        default:
            return false;
        }
    }
}