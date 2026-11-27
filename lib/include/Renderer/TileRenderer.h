#pragma once
#include <SFML/Graphics.hpp>
#include "Cave/Entity/Base.h"
#include "Image/Texture.h"
#include "Image/Manager.h"

namespace Renderer {
    class TileRenderer : public sf::Drawable, public sf::Transformable {
    public:
        /**
         * @brief Initialise with image manager.
         */
        TileRenderer(Image::Manager* imageManager);
        
        /**
         * @brief Load the given texture, and set the tile size.
         */
        bool load(const Image::Texture& texture, const sf::Vector2u& tileSize);
        
        /**
         * @brief Prepare the texture for drawing by updating the positions and textures for each tile drawn.
         * @param underlaySpaceForAlpha When true (tile layer), transparent sprites like Parasite
         *        get a Space floor so editor grey RT does not show through. Cosmic overlays pass
         *        false so Jim / whatever is underneath remains visible through alpha.
         * @param jimEmptyFullSlide When true, Jim walking into Space uses a full-body slide
         *        (no Space into-wedge). Needed while the transparent parasite overlay is up so
         *        the wedge does not read as a black square through the overlay alpha.
         */
        /// @param roseBlackUnderlay When true (editor palette / editor cave preview), Rose
        ///        and Viro get a solid black underlay so transparent sprites do not show grey RT.
        void updateTexture(const std::vector<Cave::Entity::Base>& entities, const sf::Vector2i& position, const sf::IntRect& gridRange, int gap = 0, sf::Color jimTint = sf::Color::White, bool underlaySpaceForAlpha = true, bool jimEmptyFullSlide = false, bool roseBlackUnderlay = false);
        
        /**
         * @brief Prepare the locations of the loading tiles to be drawn,
         */
        void updateLoadingTexture(const std::vector<bool>& entities, const sf::Vector2i& position, const sf::IntRect& gridRange);
        
        /**
         * @brief Render the text onto the screen.
         */
        void render(sf::RenderTarget& target, sf::RenderStates states) const;

    private:
        /**
         * @brief Override to draw text to screen.
         */
        virtual void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

        /// @brief Vertex array for draing text.
        sf::VertexArray m_vertices;

        /// @brief Texture of the tile set, for the text.
        sf::Texture m_tileset;

        /// @brief The tile size, for eahc character in the tile set.
        sf::Vector2u m_tilesize = { 0, 0 };

        /// @brief The number of colums for the tileset.
        int m_tilesetCols = 0;

        /// @brief The image manager.
        Image::Manager* m_imageManager;
    };
}