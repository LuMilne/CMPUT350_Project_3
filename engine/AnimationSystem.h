//
// Created by csobe on 2026-12-07.
//

#ifndef PLATFORMER_ANIMATIONSYSTEM_H
#define PLATFORMER_ANIMATIONSYSTEM_H
#pragma once

#include <unordered_map>

#include "AnimationComponent.h"
#include "CameraComponent.h"
#include "Entity.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "SpriteComponent.h"
#include "SystemManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

template <typename... Components>
class AnimationSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name = "AnimationSystem";
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...> *scene) override {
        auto& entMg = engine->GetEntityManager();
        auto& winMg = engine->GetWindowManager();

        for(auto it = entMg.cbegin(); it != entMg.cend(); it++) {
            // Check for SpriteComponent and AnimationComponent
            const EntityID id = it->GetID();
            if (!entMg.template HasComponent<AnimationComponent>(id) || !entMg.template HasComponent<SpriteComponent>(id)) {
                continue;
            }

            auto& anim = entMg.template GetComponent<AnimationComponent>(id);
            auto& sprite = entMg.template GetComponent<SpriteComponent>(id);

            if (entMg.template HasComponent<MovementComponent>(id)) {
                const auto& vel = entMg.template GetComponent<MovementComponent>(id).velocity;
                if (vel.y != 0) {
                    //Jump Anim
                    RunAnim(anim, "jump");
                } else if (vel.x > 0) {
                    //Run Anim
                    RunAnim(anim, "runRight");
                } else if (vel.x < 0) {
                    //Run Anim
                    RunAnim(anim, "runLeft");
                }else {
                    RunAnim(anim, "normal");
                }

                auto found = anim.animations.find(anim.current);
                if(found == anim.animations.end() || found->second.frames.empty()) {
                    continue;
                }

                Animation& toDrawAnim = found->second;
                //TODO: FINISH
                //anim.frame only matters later when we add more animation frames
                sprite.textureID = toDrawAnim.frames[anim.frame];
            }
        }
        return kContinue;
    }

private:

    void RunAnim(AnimationComponent& anim, const std::string& name) {
        if (anim.current == name) {
            return;
        }
        anim.current = name;
    }
};

}  // namespace ECSEngine

#endif  // PLATFORMER_ANIMATIONSYSTEM_H
