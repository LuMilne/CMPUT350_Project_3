#pragma once

#include <vector>

#include "InputComponent.h"
#include "LocationComponent.h"
#include "SystemManager.h"

namespace ECSEngine {
    
template <typename... Components>
class LifetimeSystem: public System<Components...> {
public:
    tSystemReturn Run(EngineView<Components...> *engine, SceneView<Components...> *scene) override {
        auto& manager = scene->GetEntityManager();
        std::vector<EntityID> expiredEntities;
        bool playerExpired = false;

        // Decrement lifetimes of all relevant entities
        for (const auto& entities : manager) {
            const EntityID eID = entities.GetID();
            if(manager.template HasComponent<LifetimeComponent>(eID)) {
                auto& lifeComp = manager.template GetComponent<LifetimeComponent>(eID);
                if (lifeComp.lifetime > 0) {
                    --lifeComp.lifetime;
                }
                if (lifeComp.lifetime == 0) {
                    playerExpired = playerExpired
                        || manager.template HasComponent<InputComponent>(eID);
                    expiredEntities.push_back(eID);
                }
            }
        }

        for (const EntityID eID : expiredEntities) {
            manager.RemoveEntity(eID);
        }

        return playerExpired ? kRestart : kContinue;
    }
    const std::string& GetName() const override {
        static std::string name("LifetimeSystem");
        return name;
    }
private:
};

}