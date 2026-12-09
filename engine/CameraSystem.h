#pragma once

#include <unordered_map>

#include "CameraComponent.h"
#include "Entity.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "SpriteComponent.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {
class WindowManager;

template <typename... Components>
class CameraSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name = "CameraSystem";
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...> *scene) override {
        auto& manager = scene->GetEntityManager();
        auto& window = scene->GetWindowManager();

        //Checks if we have a camera id yet or not. Saves checking everytime as we only have one
        //  thing thats being followed by the camera
        if (mCameraID == NULL) {
            for (auto& entities : manager) {
                if (manager.template HasComponent<CameraFollower>(entities.GetID())) {
                    mCameraID = entities.GetID();
                    break;
                }
            }
            if (mCameraID == NULL) {
                return kContinue;
            }
        }
        auto& camera = manager.template GetComponent<CameraComponent>(mCameraID);
        auto& player = manager.template GetComponentStorage<CameraFollower>().mStorage[0].entityID;

        // camera.position.x += camera.speed;

        // Camera Follow
        // Get player position on screen
        const auto& playerLoc = manager.template GetComponent<LocationComponent>(player);
        const Point2D playerScreenLoc = window.WorldToWindow(playerLoc.loc);
        const Rect bounds = window.GetWindowBounds();
        auto& playerMovement = manager.template GetComponent<MovementComponent>(player);

        followAxis(camera.position.x, playerScreenLoc.x, bounds.width, playerMovement.velocity.x, window);

        followAxis(camera.position.y, playerScreenLoc.y, bounds.height, playerMovement.velocity.y, window);

        Point2D center = camera.position;

        // Apply camera shake if present
        if(manager.template HasComponent<CameraShake>(mCameraID)){
            auto& cameraShake = manager.template GetComponent<CameraShake>(mCameraID);
            // Dampen shake as frames tick down
            center = lerp(
                center,
                {center.x + cameraShake.offset.x, center.y + cameraShake.offset.y},
                float(cameraShake.frameLimit)/6.0f);
            // Remove CameraShake at end of duration
            if(--cameraShake.frameLimit <= 0) {
                manager.template RemoveComponent<CameraShake>(mCameraID);
            }
        }

        window.SetWorldCenter(center);

        return kContinue;
    }

private:
    EntityID mCameraID{};
    float mv_alpha = 0.3f;
    float st_alpha = 0.1f;

    /**
     * @brief Returns smallest vector from min/max boundaries to location (along x-axis)
     *
     * @param location the target point on the x-axis
     * @param min the minimum(leftmost) boundary
     * @param max the maximum(rightmost) boundary
     *
     * @returns the difference from the closest boundary to the location
     */
    float getVectorToBoundary(float location, float min, float max) {
        float diffToMin = location - min;
        float diffToMax = location - max;
        if(std::abs(diffToMax) < std::abs(diffToMin)) return diffToMax;
        else return diffToMin;
    }

    /**
      * @brief Sets camera to follow in either the x or y axis
      *
      * @param cameraPos camera position
      * @param playerScreenLoc player location in screen space
      * @param boundsSize our bounds in given direction
      * @param playerVelocity players current velocity in given axis
      * @param window Our window manager
      *
      * @returns Must call for both x and y if you want both directions. If you only want x, then just
      * call for x.
      */
    //Keeps the player within the bounds of the center of the screen roughly
    void followAxis(float& cameraPos, float playerScreenLoc, float boundsSize,
                float playerVelocity, WindowManager& window) {
        float playerNormLoc = playerScreenLoc / boundsSize;
        // Check hard boundaries (outer 10% margins)
        if(playerNormLoc <= 0.1f || playerNormLoc >= 0.9f) {
            // Hard-track player
            float normVec = getVectorToBoundary(playerNormLoc, 0.1f, 0.9f);
            // Convert vector to world-coordinates
            float worldVec = window.WindowToWorld(normVec * boundsSize);
            // Hard-translate camera
            cameraPos += worldVec;
        }
        // Check soft boundaries (outer 30% margins)
        else if(playerNormLoc <= 0.3f || playerNormLoc >= 0.7f) {
            // Smooth-track player
            float normVec = getVectorToBoundary(playerNormLoc, 0.3f, 0.7f);
            // Convert vector to world-coordinates
            float worldVec = window.WindowToWorld(normVec * boundsSize);
            // Smooth-translate camera
           cameraPos = lerp(
                cameraPos, cameraPos + worldVec, mv_alpha);
        }

        // If player is not moving, track within 40% margins
        if(playerVelocity == 0.0f) {
            // Smooth-center player
            float normVec = getVectorToBoundary(playerNormLoc, 0.4f, 0.6f);
            // Convert vector to world-coordinates
            float worldVec = window.WindowToWorld(normVec * boundsSize);
            // Smooth-translate camera
            cameraPos = lerp(
                cameraPos,
                cameraPos + worldVec,
                st_alpha
            );
        }
    }

    Point2D lerp(Point2D a, Point2D b, float alpha) {
        return {
            (1-alpha) * a.x + alpha * b.x,
            (1-alpha) * a.y + alpha * b.y
        };
    }

    float lerp(float a, float b, float alpha) {
        return (1-alpha) * a + alpha * b;
    }
};

}  // namespace ECSEngine
