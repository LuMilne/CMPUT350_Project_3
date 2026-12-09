#pragma once

#include <bitset>
#include <cstdint>
#include <unordered_map>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

// This is a top-left location of an entity all other stored locations are relative to this
// location. This means that moving this single location will move anything else which is relative
// to the location such as:
// - sprite bounding boxes
// - collision bounding boxes
struct LocationComponent {
    LocationComponent(Point2D l): loc(l) {}
    Point2D loc;
};

struct MovementComponent {
    MovementComponent(Point2D v): velocity(v) {}
    Point2D velocity;  // Velocity in pixels per second
    Point2D oldVelocity = 0;
};

struct GravityComponent {
    GravityComponent(Point2D acceleration, int disabledTimer = 0)
        : acceleration(acceleration), disabledTimer(disabledTimer) {}
    Point2D acceleration;  // Acceleration in pixels per second squared
    int disabledTimer;
};

// location for respawning
struct RespawnComponent {
    RespawnComponent(Point2D l): loc(l) {}
    Point2D loc;
};

struct LifetimeComponent {
    LifetimeComponent(uint16_t t): lifetime(t), initialLifetime(t) {}
    uint16_t lifetime;
    uint16_t initialLifetime;
};

}  // namespace ECSEngine
