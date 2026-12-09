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

    /**
     * @brief sets an entities parallax based on their layer
     *
     * @param currLayer what layer our current entity is on
     */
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

                // Handle attached shaders
                sf::Shader* shader = nullptr;
                if (!spriteComp.shaderName.empty()) {
                    shader = shaderMg.GetShader(spriteComp.shaderName);
                    // Player shader loses opacity as lifetime trickles down
                    if(entMg.template HasComponent<LifetimeComponent>(id)) {
                        auto life = entMg.template GetComponent<LifetimeComponent>(id);
                        float normLifetime = float(life.lifetime) / float(life.initialLifetime);
                        shader->setUniform("remainingTime", normLifetime);
                    }
                } 
                drawSprites.push_back({spriteComp.currLayer, sprite, shader});

                // Draw sprite
                //window->draw(sprite);
            }
        }

        //Sort from: https://stackoverflow.com/questions/279854/how-do-i-sort-a-vector-of-pairs-based-on-the-second-element-of-the-pair
        //Accessed 2026-12-07 7:51
        std::stable_sort(drawSprites.begin(), drawSprites.end(), [](const auto& a, const auto& b) {
            return a.layer < b.layer;
        });

        sf::VertexArray spriteBatch (sf::PrimitiveType::Triangles);
        sf::Shader* currShader = nullptr;

        //Our sprite batching for a single draw call
        for (const auto& entry : drawSprites) {

            if (entry.shader != currShader) {
                resetAndDraw(spriteMg, currShader, window, spriteBatch);

                currShader = entry.shader;
            }

            const sf::Rect location = entry.sprite.getGlobalBounds();
            const sf::Rect atlasSample = entry.sprite.getTextureRect();

            const sf::Vector2f sourcePos(atlasSample.position);
            const sf::Vector2f sourceSize(atlasSample.size);

            float x0 = location.position.x;
            float y0 = location.position.y;
            float u0 = sourcePos.x;
            float v0 = sourcePos.y;

            float x1 = x0 + location.size.x;
            float y1 = y0 + location.size.y;
            float u1 = u0 + sourceSize.x;
            float v1 = v0 + sourceSize.y;

            //Makes a rectangle out of triangles around out sprite
            spriteBatch.append({{x0, y0}, sf::Color::White, {u0, v0}});
            spriteBatch.append({{x1, y0}, sf::Color::White, {u1, v0}});
            spriteBatch.append({{x0, y1}, sf::Color::White, {u0, v1}});
            spriteBatch.append({{x1, y0}, sf::Color::White, {u1, v0}});
            spriteBatch.append({{x1, y1}, sf::Color::White, {u1, v1}});
            spriteBatch.append({{x0, y1}, sf::Color::White, {u0, v1}});}

        resetAndDraw(spriteMg, currShader, window, spriteBatch);
        return kContinue;
    }

private:
    struct DrawEntry {
        int layer;
        sf::Sprite sprite;
        sf::Shader* shader;
    };

    //If we hit a entity with a shader that doesnt match our current one, we draw everything batched already,
    //clear the batch, make a new one and keep going
    /**
     * @brief Our draw call for sprite batching, updates shader and texture in states, draws batch, then resets the batch
     *
     * @param spriteMg our sprite manager
     * @param currentShader our current entities shader (if they have one, else nullptr)
     * @param window a shared ptr to our render window
     * @param spriteBatch our currently batched sprite vertex array
     *
     */
    void resetAndDraw(SpriteManager& spriteMg, const sf::Shader* currentShader, const std::shared_ptr<sf::RenderWindow>& window, sf::VertexArray& spriteBatch) {
        sf::RenderStates states;
        states.texture = &spriteMg.GetTexture();
        states.shader = currentShader;
        window->draw(spriteBatch, states);
        spriteBatch.clear();
    }

    //Layer, Scale
    std::map<int, float> mParallax;
    Point2D mParallaxCenter{};
};

}  // namespace ECSEngine
