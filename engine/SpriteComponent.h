#pragma once

#include <string>
#include <unordered_map>

#include "MathUtil.h"
#include "SpriteManager.h"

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
    bool WorldScene = true;

    //game default, anything else must be manually set (no parallax on layer 3)
    int currLayer = 3;

    std::string shaderName;
};

}  // namespace ECSEngine
