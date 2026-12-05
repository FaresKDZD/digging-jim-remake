#pragma once

#include <SFML/Audio.hpp>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <string>
#include <memory>
#include "Sound/Effect.h"
#include "Sound/Music.h"

namespace Sound {

    /**
     * @class Manager
     * @brief Handles loading, playback, and management of all sound effects in the game.
     *
     * Sounds are identified using the Sound::Effect enum.
     */
    class Manager {
    public:
        /// @brief Construct a new Sound Manager instance.
        Manager();

        /// @brief Load game sound effects into memory.
        /// @param includeMusic If false, skip the main-menu music track.
        void loadAllSounds(bool includeMusic = true);

        /// @brief True after loadAllSounds has loaded effect buffers.
        bool soundsLoaded() const { return !m_buffers.empty(); }

        /**
         * @brief Play a sound effect once.
         *
         * Creates a temporary sound instance for one-shot playback,
         * stored in @ref m_activeSounds to ensure it remains alive until finished.
         *
         * @param effect Enum identifier of the sound effect to play.
         */
        void play(const Sound::Effect& effect, float pitch = 1.f);

        /**
         * @brief Play one slice of a buffer, then stop.
         * Used for the 12 notes packed in singing_notes.wav.
         */
        void playSlice(const Sound::Effect& effect, float offsetSeconds, float durationSeconds);

        /// @brief Play the last @p seconds of a loaded effect. Shorter clips play in full.
        void playEnding(const Sound::Effect& effect, float seconds);

        /**
         * @brief Play a sound effect in a continuous loop.
         * @param effect Enum identifier of the sound effect to loop.
         */
        void loop(const Sound::Effect& effect);

        /**
         * @brief Stop playback of a specific sound effect.
         * @param effect Enum identifier of the sound effect to stop.
         */
        void stop(const Sound::Effect& effect);

        /**
         * @brief Soft-stop: ramp volume to silence then stop (for cutting one-shots short).
         * @param durationSeconds Length of the volume ramp.
         */
        void fadeOut(const Sound::Effect& effect, float durationSeconds = 0.45f);

        /**
         * @brief Check whether a sound effect is currently playing.
         * 
         * @param effect Enum identifier of the sound effect.
         * 
         * @return true if the sound is playing, false otherwise.
         */
        bool isPlaying(const Sound::Effect& effect) const;

        /**
         * @brief Play a music track; only one track can play at a time.
         * 
         * @param music Enum identifier for the music.
         */
        void playMusic(const Sound::Music& music);

        /**
         * @brief Stop playback of the currently playing music.
         */
        void stopMusic();

        /**
         * @brief Set the volume.
         */
        void setVolume(const float& volume);

        /**
         * @brief Update the sound manager (removes finished sounds from active list).
         */
        void update();

    private:
        /**
         * @brief Load a single sound effect from file.
         * 
         * @param effect Enum identifier for the sound effect.
         * @param filename Path to the sound file.
         */
        void loadSound(const Sound::Effect& effect, const std::string& filename);

        /**
         * @brief Load a single music track from file.
         * 
         * @param music Enum identifier for the music.
         * @param filename Path to the music file.
         */
        void loadMusic(const Sound::Music& music, const std::string& filename);

        /// @brief Map of sound effect identifiers to their loaded buffers.
        std::unordered_map<Sound::Effect, sf::SoundBuffer> m_buffers;

        /// @brief Map of sound effect identifiers to their active sound objects.
        std::unordered_map<Sound::Effect, std::unique_ptr<sf::Sound>> m_sounds;

        struct ActiveSound {
            std::unique_ptr<sf::Sound> sound;
            /// @brief Stop once playback reaches this offset. Zero means play the whole buffer.
            sf::Time stopAt{};
        };

        /// @brief List of all currently active (playing) sounds.
        std::vector<ActiveSound> m_activeSounds;

        /// @brief One-shot effects already started this frame; duplicates are ignored.
        std::unordered_set<Sound::Effect> m_playedThisFrame;

        /// @brief Choir notes already started this frame (one voice per pitch).
        bool m_sungNote[12]{};

        /// @brief Map of music identifiers to their loaded tracks.
        std::unordered_map<Sound::Music, std::unique_ptr<sf::Music>> m_music;

        /// @brief Current volume for audio
        float m_volume = 100.0;

        /// @brief Pointer to the currently playing music track, if any.
        sf::Music* m_currentMusic = nullptr;

        struct FadeOutState {
            float duration = 0.45f;
            float elapsed = 0.f;
            float startVolume = 50.f;
        };
        std::unordered_map<Sound::Effect, FadeOutState> m_fadeOuts;
        sf::Clock m_fadeClock;
        bool m_fadeClockStarted = false;

        void applyVolumeToEffect(const Sound::Effect& effect, float volume);
    };

}
