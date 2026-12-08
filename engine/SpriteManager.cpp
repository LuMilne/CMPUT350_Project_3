#include "SpriteManager.h"

#include <stdexcept>
#include <utility>

#include "SFML/Graphics/Image.hpp"

namespace ECSEngine {

SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
    // Load subtexture (******** maybe dont need this anymore **********)
    sf::Texture subtexture;
    bool load = subtexture.loadFromFile(
        texturePath,
        false,
        sf::IntRect(
            {static_cast<int>(sourceRect.topLeft.x), static_cast<int>(sourceRect.topLeft.y)},
            {static_cast<int>(sourceRect.width), static_cast<int>(sourceRect.height)}
        )
    );
    if(!load) { // Verify that subtexture was loaded successfully
        throw std::runtime_error("Failed to load " + texturePath);
    }

    //Sets up our blank sheet the first time
    int sheetSize = 2048;
    if (!sheetMade) {
        const sf::Image sheet(sf::Vector2u(sheetSize, sheetSize), sf::Color::Transparent);
        if (!mTexture.loadFromImage(sheet)) {
            throw std::runtime_error("Failed to create sheet");
        }
        sheetMade = true;
    }

    int h = int(sourceRect.height);
    int w = int(sourceRect.width);

    //Loads our image from texture location
    sf::Image im;
    if (!im.loadFromFile(texturePath)) {
        throw std::runtime_error("Failed to load " + texturePath);
    }


    //Builds an image(tex) that well be using to add to spritesheet
    //In case our texture is smaller than the bounding box, we have a transparent background
    sf::Image tex(sf::Vector2u(w, h), sf::Color::Transparent);
    //tex.copy(im, {0,0}, sf::IntRect({static_cast<int>(sourceRect.topLeft.x), static_cast<int>(sourceRect.topLeft.y)}, {w, h}));
    if (!tex.copy(im, {0,0}, sf::IntRect({static_cast<int>(sourceRect.topLeft.x), static_cast<int>(sourceRect.topLeft.y)}, {w, h}))) {
        throw std::runtime_error("Failed to load " + texturePath);
    }

    //Moving down a row in the sheet when we cant fit anymore in the x
    if (mColMinX + w + 1 > sheetSize) {
        mColMinX = 0;
        mRowMinY = mRowMaxY;
    }

    if (mRowMinY + h > sheetSize) {
        throw std::runtime_error("No Space Left For: " + texturePath);
    }

    sf::Vector2u dest(mColMinX, mRowMinY);
    mColMinX += w + 1;
    //Sets it so that either it stays the same or matches the min (top) plus the height of the new tex being added
    mRowMaxY = std::max(mRowMaxY, mRowMinY + h + 1);

    //mTexture is our sprite sheet
    mTexture.update(tex, dest);

    size_t currentSize = mSpriteOld.size();

    // Add texture to mTextures
    //mTextures.insert({nextID, std::move(subtexture)});
    // Construct a sprite and add to mSprites
    mSpriteOld.insert({nextID, sf::Sprite(mTexture, sf::IntRect({int(dest.x), int(dest.y)}, {w, h}))});
    assert(currentSize + 1 == mSpriteOld.size()); // Verify that element was added
    return nextID++;
}

sf::Sprite& SpriteManager::GetSprite(SpriteID id) {
    const auto it = mSpriteOld.find(id);
    if(it == mSpriteOld.end()) { // Verify that mSprites has a sprite at 'id'
        throw std::runtime_error("Sprite not found");
    }

    //static sf::Texture dummyTexture;
    //static sf::Sprite dummy(dummyTexture);
    //return dummy;

    //TODO: IDEA
    //Store sprites into the layers that they occupy so when we need to itterate through the sprites
    //to see if its in layer we only need to itterate through the layer list

    return it->second;
}

}  // namespace ECSEngine