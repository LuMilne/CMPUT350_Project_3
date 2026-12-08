#pragma once

#include <bitset>
#include <unordered_map>

#include "MathUtil.h"
#include "SFML/Graphics/Shader.hpp"
#include "SpriteManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

// The sprite rectangle is relative to the entity location in the world
// This is only defined if an entity also has a LocationComponent.
class SpriteComponent {
public:
    SpriteComponent() = default;
    SpriteComponent(SpriteID textureID, const Rect& bounds, bool worldSpace = true)
        : textureID(textureID), bounds(bounds), worldSpace(worldSpace) {}
    SpriteID textureID;
    Rect bounds;
    bool worldSpace;  // If false, this sprite is drawn in screen space instead of world space

    //Test Ideas for part 3
    //Have a name like "jump1" or "run1", "run2", etc.
    std::unordered_map<std::string, SpriteID*> sprites;

    bool WorldScene = true;

    //Could set the default to the game and then just change it for stuff that's on a different layer
    int currLayer = 3;
    //Or
    //enum Layer {Background1, Background2, Background3, Level, Pause, MainMenu};

    //Remember to apply when drawing
    sf::Shader* shader = nullptr;
private:
};

}  // namespace ECSEngine
