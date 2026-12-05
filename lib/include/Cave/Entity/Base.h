#pragma once
#include <algorithm>
#include <optional>
#include <type_traits>
#include <vector>
#include "Cave/Entity/Animation.h"
#include "Cave/Entity/Facing.h"
#include "Cave/Entity/Trait.h"
#include "Cave/Entity/Transition.h"
#include "Cave/Entity/Type.h"
#include "Cave/Entity/Direction.h"

namespace Cave::Entity {

    /**
     * @brief Base class for all cave entities.
     *
     * All game entities inherit from this class.
     */
    class Base {
    public:

        /// @brief Construct an empty entity with no type.
        Base() : m_type(Type::NoType) {}

        /**
         * @brief Construct an entity with a fixed texture.
         *
         * @param type Entity type.
         * @param textureIndex The texture index for the entity.
         */
        Base(Type type, int textureIndex)
            : m_type(type), m_animation(Animation({ textureIndex }, 0)) {
        }

        /**
         * @brief Construct an entity with a predefined animation sequence.
         *
         * @param type Entity type.
         * @param animation Animation sequence for this entity.
         */
        Base(Type type, Animation animation)
            : m_type(type), m_animation(std::move(animation)) {
        }

        /// @brief Virtual destructor for safe polymorphic use.
        virtual ~Base() = default;

        /// @brief Get the type of this entity.
        Type getType() const { return m_type; }

        // ---------------------------------------------------------------------
        // Traits
        // ---------------------------------------------------------------------

        /// @brief Add a trait to the entity (e.g., pushable, crushable).
        void addTrait(Trait trait) { m_traits |= trait; }

        /// @brief Remove a trait from the entity.
        void removeTrait(Trait trait) {
            using U = std::underlying_type_t<Trait>;
            m_traits = static_cast<Trait>(static_cast<U>(m_traits) & ~static_cast<U>(trait));
        }

        /**
         * @brief Check if the entity has a specific trait.
         * @param trait The trait to check.
         * @return True if the entity has the trait, false otherwise.
         */
        bool hasTrait(const Trait& trait) const { return checkTrait(m_traits, trait); }

        // ---------------------------------------------------------------------
        // Animation
        // ---------------------------------------------------------------------

        /// @brief Get the current animation for the entity.
        Animation getAnimation() const { return m_animation; }

        /// @brief Current animation without copying the frame list.
        const Animation& animation() const { return m_animation; }

        /**
         * @brief Replace the entity's animation.
         * @param animation The new animation sequence.
         */
        void setAnimation(const Animation& animation) {
            if (m_animation != animation) {
                m_animation = animation;
            }
        }

        /// @brief Advance the animation and transition states by one step.
        void updateAnimation() {
            m_animation.update();
            if (m_transition) {
                m_transition->updateAnimation();
            }
        }

        /// @brief Play the current animation forwards or backwards.
        void setAnimationReverse(bool playReverse) {
            m_animation.reverse = playReverse;
        }

        /// @brief Jump to a frame in the current animation without replacing it.
        void setAnimationFrame(int frame) {
            if (m_animation.frames.empty()) return;
            const int count = static_cast<int>(m_animation.frames.size());
            m_animation.currentFrame = ((frame % count) + count) % count;
        }

        /// @brief Check if the animation has looped at least once.
        bool animationLoopCompleted() const { return m_animation.loopCompleted; }

        /// @brief Get the texture index of the current animation frame.
        int getCurrentTextureIndex() const { return m_animation.getTextureIndex(); }

        /// @brief Get the texture index of the previous animation frame during a transition.
        int getPreviousTextureIndex() const {
            return m_transition ? m_transition->getTextureIndex() : NO_TEXTURE_INDEX;
        }

        // ---------------------------------------------------------------------
        // Transitions
        // ---------------------------------------------------------------------

        /**
         * @brief Apply an "away" transition in the given direction.
         * @param direction Direction of movement.
         * @param animation Animation to apply during transition.
         */
        void applyAwayTransition(const Cave::Entity::Direction& direction, Animation& animation, int slideInc = 4) {
            if (direction == Cave::Entity::Direction::NO_DIRECTION) {
                return;
            }
            int i = static_cast<int>(direction);
            m_transition = Transition(awayTransitions[i], animation, slideInc);
        }

        /**
         * @brief Apply a "push" transition in the given direction.
         * @param direction Direction of movement.
         * @param animation Animation to apply during transition.
         */
        void applyPushTransition(const Cave::Entity::Direction& direction, Animation& animation, int slideInc = 4) {
            if (direction == Cave::Entity::Direction::NO_DIRECTION) {
                return;
            }
            int i = static_cast<int>(direction);
            m_transition = Transition(pushTransitions[i], animation, slideInc);
        }

        /**
         * @brief Apply an "into" transition in the given direction.
         * @param direction Direction of movement.
         * @param animation Animation to apply during transition.
         */
        void applyIntoTransition(const Cave::Entity::Direction& direction, Animation& animation, int slideInc = 4) {
            if (direction == Cave::Entity::Direction::NO_DIRECTION) {
                return;
            }
            int i = static_cast<int>(direction);
            m_transition = Transition(intoTransitions[i], animation, slideInc);
        }

        /**
         * @brief Reapply transition type with a new animation.
         * @param animation The animation to use for the transition.
         */
        void applyTransitionAmination(Animation& animation) {
            if (!m_transition) {
                return;
            }
            m_transition = Transition(m_transition->getType(), animation);
        }

        /**
         * @brief Transfer this entity�s transition state to another entity.
         * @param entity The target entity to receive the transition.
         */
        void transferTransition(Base& entity) {
            if (!m_transition) {
                return;
            }
            entity.m_transition = std::move(m_transition);
        }

        /// @brief Speed or slow the current slide without changing how it is drawn.
        void setTransitionDisplacementIncrement(int inc) {
            if (!m_transition) {
                return;
            }
            m_transition->setDisplacementIncrement(inc);
        }

        /// @brief Snap slide progress to match another entity (e.g. bubble over prey).
        void setTransitionDisplacement(int displacement) {
            if (!m_transition) {
                return;
            }
            m_transition->setDisplacement(displacement);
        }

        /// @brief Drop any in-progress slide so the entity draws fully in its tile.
        void clearTransition() {
            m_transition = std::nullopt;
        }

        /// @brief Terminate the current transition unless it is an "away" transition.
        void terminateCurrentTransition() {
            if (!m_transition || m_transition->isAway()) {
                return;
            }
            if (m_transition->isPush()) {
                m_transition->changeToAway();
                return;
            }
            m_transition = std::nullopt;
        }

        /// @brief Terminate the previous transition unless it is an "into" transition.
        void terminatePreviousTransition() {
            if (!m_transition || m_transition->isInto()) {
                return;
            }
            if (m_transition->isPush()) {
                m_transition->changeToInto();

                return;
            }
            m_transition = std::nullopt;
        }

        /// @brief Get the direction of the previous transition.
        Cave::Entity::Direction getPreviousDirection() {
            if (!m_transition) {
                return Cave::Entity::Direction::NO_DIRECTION;
            }
            return m_transition->getPreviousDirection();
        }

        /// @brief Update displacement and handle transition completion.
        void updateTransition() {
            if (m_transition) {
                if (m_transition->isFinished()) {
                    m_transition = std::nullopt;
                }
                else {
                    m_transition->updateDisplacement();
                }
            }
        }

        /// @brief Check if the entity is currently in transition.
        bool isTransitioning() const {
            return m_transition.has_value();
        }

        /// @brief True when this tile is sliding into its cell.
        bool isIntoTransition() const {
            return m_transition && m_transition->isInto();
        }

        /// @brief True when this tile is vacating via an away slide.
        bool isAwayTransition() const {
            return m_transition && m_transition->isAway();
        }

        /// @brief True when this tile is the middle cell of a push slide.
        bool isPushTransition() const {
            return m_transition && m_transition->isPush();
        }

        /// @brief Pixel displacement of the current slide (0-32).
        int getTransitionDisplacement() const {
            return m_transition ? m_transition->getDisplacement() : 32;
        }

        /// @brief Grid direction of the current slide.
        Direction getTransitionDirection() const {
            return m_transition ? m_transition->getMoveDirection() : Direction::NO_DIRECTION;
        }

        /// @brief True when the entity draws fully in its cell (no slide, or slide complete).
        bool isFullyInTile() const {
            return !m_transition || m_transition->isFinished();
        }

        /// @brief Copy the away-slide animation if this tile is vacating in `direction`.
        std::optional<Animation> copyAwayAnimation(const Direction& direction) const {
            if (!m_transition || direction == Direction::NO_DIRECTION) return std::nullopt;
            if (m_transition->getType() != awayTransitions[static_cast<int>(direction)])
                return std::nullopt;
            return m_transition->getAnimation();
        }

        // ---------------------------------------------------------------------
        // Rendering helpers
        // ---------------------------------------------------------------------

        /**
         * @brief Get the current animation screen-space position for rendering.
         * @return Rectangle in screen coordinates.
         */
        sf::IntRect getCurrentPosition() const {
            if (!m_transition) {
                return { { 0, 0 }, { 32, 32 } };
            }
            if (m_transition->isCurrent()) {
                return m_transition->getMovingPosition();
            }
            return m_transition->getStaticPosition();
        }

        /**
        * @brief Get the previous transition screen-space position for rendering.
        * @return Rectangle in screen coordinates.
        */
        sf::IntRect getPreviousPosition() const {
            if (!m_transition) {
                return { { 0, 0 }, { 32, 32 } };
            }
            if (m_transition->isCurrent()) {
                return m_transition->getStaticPosition();
            }
            return m_transition->getMovingPosition();
        }

        /**
         * @brief Get texture coordinates of the current animation frame.
         * @return Rectangle of texture coordinates.
         */
        sf::IntRect getCurrentTextureCoords() const {
            if (!m_transition) {
                return { { 0, 0 }, { 32, 32 } };
            }
            if (m_transition->isCurrent()) {
                return m_transition->getMovingTextureCoords();
            }
            return m_transition->getStaticTextureCoords();
        }

        /**
         * @brief Get texture coordinates of the previous transition animation frame.
         * @return Rectangle of texture coordinates.
         */
        sf::IntRect getPreviousTextureCoords() const {
            if (!m_transition) {
                return { { 0, 0 }, { 32, 32 } };
            }
            if (m_transition->isCurrent()) {
                return m_transition->getStaticTextureCoords();
            }
            return m_transition->getMovingTextureCoords();
        }

        // ---------------------------------------------------------------------
        // Public state flags
        // ---------------------------------------------------------------------

        /// @brief Flag to be used if the entity is falling
        bool falling = false;

        /// @brief One-tick delay after losing support before a fall actually starts.
        bool fallPending = false;

        /// @brief True only after an actual gravity/slip move this drop. Prevents
        /// standstill crush/explode while resting on another fallable.
        bool airborne = false;

        /// @brief Flag to be used if the entity is currently moving.
        bool moving = false;

        /// @brief Internal flag to prevent reprocessing.
        bool processed = true;

        /// @brief Current facing direction.
        Facing facing = Facing::NEUTRAL;

        /// @brief Combined traits of the entity.
        Trait m_traits = Trait::None;

        /// @brief Last movement direction.
        Cave::Entity::Direction direction = Cave::Entity::Direction::NO_DIRECTION;

        /// @brief Locked pathfinding target cell, or -1 if none.
        int targetIndex = -1;

        /// @brief Extra per-entity counter (Well spawn credit, unused elsewhere).
        int spawnCredit = 0;

        /// @brief Extra per-entity payload (Chaos craze option and counters).
        int extra = 0;

        /// @brief Spawn cell a Jimlin returns to after a duty cycle, or -1.
        int homeIndex = -1;

        /// @brief Ticks a Jimlin has been active since last rest.
        int dutyTicks = 0;

        /// @brief Consecutive ticks a hive member has been immobilized with no escape.
        int stuckTicks = 0;

        /// @brief Sticky hive overflow assignment — parks in living rooms until actives need them.
        bool hiveLivingExtra = false;

        /// @brief Puppeteer overlay pack (phase << 2 | frame). 0 = none. Moves with the entity.
        int puppeteerAura = 0;

        /// @brief Cell of the controlling Puppeteer while aura is active, else -1.
        int puppeteerOwner = -1;

        /// @brief Sentinel bubble phase (0=none, 1=intro, 2=hold, 3=outro). Moves with the entity.
        int sentinelBubble = 0;

        /// @brief Ticks in the current Sentinel bubble phase / hold countdown.
        int sentinelBubbleTicks = 0;

        /// @brief Viro infection countdown in render frames (0 = not infected).
        int viroInfectFrames = 0;

        /// @brief Viro overlay: -1 none/done, -2 mounting slide, >=0 infest strip active.
        int viroInfestOverlay = -1;

        /// @brief Consecutive game ticks this monster has spent in water (drown timer).
        int waterTicks = 0;

    protected:

        /// @brief Entity type identifier.
        Type m_type;

        /// @brief Current animation.
        Animation m_animation;

        /// @brief Optional current transition.
        std::optional<Transition> m_transition;
    };

} // namespace Cave::Entity
