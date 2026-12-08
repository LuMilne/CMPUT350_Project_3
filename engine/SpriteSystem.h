#pragma once

#include <bitset>
#include <map>
#include <stdexcept>
#include <unordered_map>
#include <algorithm>

#include "CameraComponent.h"
#include "EntityManager.h"
#include "MathUtil.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/Shader.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

template <typename... Components>
class SpriteSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("SpriteSystem");
        return name;
    }

    void SetLayerParallax(int currLayer) {
        switch(currLayer) {
            case 0:
                mParallax[currLayer] = 0.5f;
                break;
            case 1:
                mParallax[currLayer] = 0.3f;
                break;
            case 2:
                mParallax[currLayer] = 0.1f;
                break;
            case 3:
                mParallax[currLayer] = 1.f;
                break;
            case 4:
                mParallax[currLayer] = 0.f;
                break;
            case 5:
                mParallax[currLayer] = 0.f;
                break;
            case 6:
                mParallax[currLayer] = 0.f;
                break;
            case 7:
                mParallax[currLayer] = 0.f;
                break;

        }
    }

    void SetParallaxCenter(const Point2D& center) {
        mParallaxCenter = center;
    }


    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...> *scene) override {
        auto& entMg = scene->GetEntityManager();
        auto& winMg = scene->GetWindowManager();
        auto& spriteMg = scene->GetSpriteManager();
        auto& shaderMg = scene->GetShaderManager();
        auto window = winMg.GetWindow();

        std::vector<DrawEntry> drawSprites;
        // Iterate and draw any entity with a SpriteComponent
        for(auto it = entMg.cbegin(); it != entMg.cend(); it++) {
            // Check for SpriteComponent and LocationComponent
            const EntityID id = it->GetID();
            if(entMg.template HasComponent<SpriteComponent>(id)) {
                // Extract sprite and info
                const SpriteComponent spriteComp = entMg.template GetComponent<SpriteComponent>(id);
                sf::Sprite sprite = spriteMg.GetSprite(spriteComp.textureID);    // Just a copy. Don't edit sprite info
                // Determine if this is a world entity or a screen entity
                if(spriteComp.worldSpace) { // World entity
                    if(!entMg.template HasComponent<LocationComponent>(id)) {
                        throw std::runtime_error("Worldspace entity has no LocationComponent.");
                    }

                    // Retrieve world location
                    const LocationComponent location = entMg.template GetComponent<LocationComponent>(id);

                    // Convert to screen space
                    // Position (world position is location component + sprite component offset)
                    Point2D screenPosition = winMg.WorldToWindow(Point2D(
                        location.loc.x + spriteComp.bounds.topLeft.x,
                        location.loc.y + spriteComp.bounds.topLeft.y
                    ));

                    //Parallax
                    //Maybe add an if statement or preset the parallax earlier for more control
                    SetLayerParallax(spriteComp.currLayer);
                    const auto parallax = mParallax.find(spriteComp.currLayer);
                    const float parallaxFactor = parallax == mParallax.end() ? 1.f : parallax->second;
                    const float cameraOffset = winMg.GetWorldCenter().x - mParallaxCenter.x;
                    screenPosition.x += (1.f - parallaxFactor) * winMg.WorldToWindow(cameraOffset);

                    sprite.setPosition({screenPosition.x, screenPosition.y});

                    // Scale (from texture dimzensions to screen-space dimensions)
                    const auto spriteSize = sprite.getTextureRect().size;
                    const float screenWidth = winMg.WorldToWindow(spriteComp.bounds.width);
                    const float screenHeight = winMg.WorldToWindow(spriteComp.bounds.height);

                    sprite.setScale({
                        screenWidth / float(spriteSize.x),
                        screenHeight / float(spriteSize.y)
                    });
                } else {
                    const LocationComponent location = entMg.template GetComponent<LocationComponent>(id);
                    sprite.setPosition({location.loc.x + spriteComp.bounds.topLeft.x, location.loc.y + spriteComp.bounds.topLeft.y});
                    auto textureSize = sprite.getTextureRect().size;
                    sprite.setScale({spriteComp.bounds.width / textureSize.x, spriteComp.bounds.height / textureSize.y});
                }

                sf::Shader* shader = nullptr;
                if (!spriteComp.shaderName.empty()) {
                    shader = shaderMg.GetShader(spriteComp.shaderName);
                }
                drawSprites.push_back({spriteComp.currLayer, sprite, shader});

                // Draw sprite
                //window->draw(sprite);
            }
        }

        //Sort from: https://www.geeksforgeeks.org/cpp/sort-a-list-of-pairs-in-cpp/
        //Accessed 2026-12-05 11:25pm
        //drawSprites.std::sort([](const auto& a, const auto& b) { //NOTE: When I add "SceneView<Components...> *scene" to the constructor, sort breaks(??? HUH)
            //return a.first < b.first;
        //});
        //Sort from: https://stackoverflow.com/questions/279854/how-do-i-sort-a-vector-of-pairs-based-on-the-second-element-of-the-pair
        //Accessed 2026-12-07 7:51
        std::stable_sort(drawSprites.begin(), drawSprites.end(), [](const auto& a, const auto& b) {
            return a.layer < b.layer;
        });

        // Draw sprites in layer order, applying each component's optional shader.
        for (const auto& entry : drawSprites) {
            sf::RenderStates states;
            states.shader = entry.shader;
            window->draw(entry.sprite, states);
        }
        return kContinue;
    }

private:
    struct DrawEntry {
        int layer;
        sf::Sprite sprite;
        sf::Shader* shader;
    };

    //Layer, Scale
    std::map<int, float> mParallax;
    Point2D mParallaxCenter{};
};

}  // namespace ECSEngine
