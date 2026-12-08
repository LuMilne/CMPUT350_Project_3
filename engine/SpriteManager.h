#pragma once

#include <unordered_map>
#include <vector>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

using SpriteID = size_t;

class SpriteManager {
public:
    SpriteManager() = default;
    ~SpriteManager() = default;
    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);
    sf::Sprite& GetSprite(SpriteID id);
	sf::Texture &GetTexture() { return mTexture; }


private:
	int mRowMinY = 0, mRowMaxY = 0, mColMinX = 0;
	sf::Texture mTexture;   //Our sprite sheet
	std::unordered_map<std::string, SpriteID> mSpriteMap;
	std::vector<sf::Sprite> mSprites;
    SpriteID nextID = 0;
    bool sheetMade = false;

    //How we had ours:
    std::unordered_map<SpriteID,sf::Texture>  mTextures;
    std::unordered_map<SpriteID,sf::Sprite>  mSpriteOld;
};

}  // namespace ECSEngine
