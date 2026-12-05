#pragma once

namespace Sound {

    /**
     * @enum Effect
     * @brief Identifiers for all sound effects used in the game.
     *
     * Each value in this enum corresponds to a cave interaction that plays a sound effect.
     * The enum is used by the Sound::Manager to trigger and play sounds.
     */
    enum class Effect {
        /// @brief Amoeba activity sound.
        Amoeba,

        /// @brief Breaking of a fragile diamond.
        Break,

        /// @brief CaveGull explosion.
        CaveGullExplosion,

        /// @brief A diamond is collected.
        Collect,

        /// @brief Diamond is dropped.
        DiamondDrop,

        /// @brief Diamond lands.
        DiamondLand,

        /// @brief Digging traversing through dirt.
        Dig,

        /// @brief Fallable object (except diamond) is dropped.
        /// Also used when a pushable cave entity is pushed.
        Drop,

        /// @brief General explosion.
        Explosion,

        /// @brief Fallable object (except diamond) lands.
        Land,

        /// @brief Sand lands.
        SandLand,

        /// @brief Magic wall active sound.
        MagicWall,

        /// @brief Start door opening sound.
        Open,

        /// @brief Plasma spawn sound.
        Plasma,

        /// @brief Macow egg hatching.
        EggHatch,

        /// @brief Chum growth (pitched-down plasma).
        Chum,

        /// @brief Charger enrage / charge windup.
        Enrage,

        /// @brief Fusion 1 teleport / Pegul fusion (slowed diamond collect).
        Haze,

        /// @brief Puffer expanding to 3x3.
        Inflate,

        /// @brief Puffer shrinking back to 1x1.
        Deflate,

        /// @brief Jim moving through a tube.
        Tube,

        /// @brief Unlocking the exit door.
        Unlock,

        /// @brief Jim is awarded an extra life.
        Yahoo,

        /// @brief Jim completes a cave.
        Yippee,

        /// @brief Looping Grouper alarm ambience.
        Wawa,

        /// @brief Agent starts emitting its aggro wave field.
        Agent,

        /// @brief Puppeteer possess wave / hunt ambience.
        Puppeteer,

        /// @brief Quasar beam shot (3s kill loop).
        Quasar,

        /// @brief Sentinel protect-wave pulse.
        Sentinel,

        /// @brief Rose growth / plant burst death.
        Plant,

        /// @brief Underwater explosion / bubble burst.
        Bubbles,

        /// @brief Soul forming from elixir surface.
        Soul,

        /// @brief Funnel soul absorb / Molder soul→bullet convert.
        SoulDeform,

        /// @brief Flipflop changing between solid and passable.
        Beat,

        /// @brief Questo proximity chatter (3s, player inside the 9x9).
        QuestoSpeech,

        /// @brief Questo quest-complete cheer and vanish.
        QuestoComplete,

        /// @brief Twelve choir notes, 0.5s each, packed in singing_notes.wav.
        SingingNotes
    };

}
