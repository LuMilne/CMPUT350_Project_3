//
// Created by csobe on 2026-12-07.
//

#ifndef PLATFORMER_ANIMATIONSYSTEM_H
#define PLATFORMER_ANIMATIONSYSTEM_H
#pragma once

#include "AnimationComponent.h"
#include "Entity.h"
#include "LocationComponent.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

template <typename... Components>
class AnimationSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name = "AnimationSystem";
        return name;
    }


    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...> *scene) override {
        auto& entMg = scene->GetEntityManager();

        for(auto it = entMg.cbegin(); it != entMg.cend(); it++) {
            // Check for SpriteComponent and AnimationComponent
            const EntityID id = it->GetID();
            if (!entMg.template HasComponent<AnimationComponent>(id) || !entMg.template HasComponent<SpriteComponent>(id)) {
                continue;
            }

            auto& anim = entMg.template GetComponent<AnimationComponent>(id);
            auto& sprite = entMg.template GetComponent<SpriteComponent>(id);

            if (entMg.template HasComponent<MovementComponent>(id)) {
                const auto& movComp = entMg.template GetComponent<MovementComponent>(id);
                const auto& vel = movComp.velocity;
                //Checks velocity to see what animation needs to play
                if (vel.y != 0) {
                    if (anim.current != "jump" && anim.current != "jumpStartStop") {
                        RunAnim(anim, "jumpStartStop");
                    }else {
                        RunAnim(anim, "jump");
                    }

                } else if (vel.x > 0 || vel.x < 0) {
                    //Run Anim
                    RunAnim(anim, "run");

                }else {
                    if (anim.current == "jump") {
                        RunAnim(anim, "jumpStartStop");
                    }else {
                        RunAnim(anim, "normal");
                    }
                }

                auto found = anim.animations.find(anim.current);
                if(found == anim.animations.end() || found->second.frames.empty()) {
                    continue;
                }

                Animation& toDrawAnim = found->second;

                //Sets our animation frame for multiframe animations (changes every 3 ticks(frames), so abt 20 times a second)
                if (++anim.ticks >= toDrawAnim.animationSpeed) {
                    anim.ticks = 0;
                    anim.frame = (anim.frame + 1) % toDrawAnim.frames.size();
                }
                sprite.textureID = toDrawAnim.frames[anim.frame];
            }
        }
        return kContinue;
    }

private:

    /**
 * @brief Sets our animation components "current" texture to the name given if its different
 *
 * @param anim animation component
 * @param name Name in the map for our animation. i.e. jump, run, etc.
 *
 * @note Just sets the animation components current string field which is used to update our sprites
 * textureId later
 */
    void RunAnim(AnimationComponent& anim, const std::string& name) {
        if (anim.current == name) {
            return;
        }
        anim.current = name;
        anim.frame = 0;
        anim.ticks = 0;
    }
};

}  // namespace ECSEngine

#endif  // PLATFORMER_ANIMATIONSYSTEM_H
