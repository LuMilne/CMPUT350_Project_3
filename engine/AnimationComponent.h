//
// Created by csobe on 2026-12-07.
//

#ifndef PLATFORMER_ANIMATIONCOMPONENT_H
#define PLATFORMER_ANIMATIONCOMPONENT_H
#pragma once

#include <unordered_map>
#include "LocationComponent.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

struct Animation {
    std::vector<SpriteID> frames;
    int animationSpeed = 3;
};

struct AnimationComponent {
    //Have a name like "jump1" or "run1", "run2", etc.
    std::unordered_map<std::string, Animation> animations;
    std::string current;
    int frame = 0;  //We'll mod 60 this later or alternitivly set back to 0 at 60
    int ticks = 0;  //Set back to 0 later
};

}  // namespace ECSEngine

#endif  // PLATFORMER_ANIMATIONCOMPONENT_H
