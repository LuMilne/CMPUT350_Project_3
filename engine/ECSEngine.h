#pragma once

#include <vector>

#include "CameraComponent.h"
#include "CollisionComponent.h"
#include "EntityManager.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "ScoreComponent.h"
#include "ShaderManager.h"
#include "SoundManager.h"
#include "SpawnComponent.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include "Scene.h"

/*
 - Now minimizing the amount of code run in ECSEngine
 - ECSEngine now handles running Scenes (see Scene.h)
 - When told to run, runs the top scene continuously 
*/

namespace ECSEngine {

template <typename... Components>
class EngineView {
public:
    virtual SoundManager& GetSoundManager() = 0;
    virtual ShaderManager& GetShaderManager() = 0;
    virtual SpriteManager& GetSpriteManager() = 0;
    virtual EntityManager<Components...>& GetEntityManager() = 0;
    virtual WindowManager& GetWindowManager() = 0;
};

template <typename... Components>
class ECSEngine : public EngineView<Components...> {
public:
    ECSEngine(unsigned int width, unsigned int height, const std::string& name);
    ~ECSEngine();

    void Run();

    SoundManager& GetSoundManager() override { return mSoundManager; }

    ShaderManager& GetShaderManager() override { return mShaderManager; }

    SpriteManager& GetSpriteManager() override { return mSpriteManager; }

    EntityManager<Components...>& GetEntityManager() override { return mEntityManager; }

    WindowManager& GetWindowManager() override { return mWindowManager; }

    SystemManager<Components...>& GetSystemManager() { return mSystemManager; }

    std::shared_ptr<SceneView<Components...>> GetScene()
	{
		return mScenes.back();
	}
	std::shared_ptr<SceneView<Components...>> MakeScene()
	{
		auto ptr = new ECSScene<Components...>(mWindowManager);
		return std::shared_ptr<ECSScene<Components...>>(ptr);
	}
	void AddScene(std::shared_ptr<SceneView<Components...>> scene)
	{
		mNewScenes.push_back(scene);
	}
	void PopScene()
	{
		mScenes.pop_back();
	}

private:
    bool ProcessEvents();
    void DebugDraw();

    EntityManager<Components...> mEntityManager;
    SystemManager<Components...> mSystemManager;
    SpriteManager mSpriteManager;
    ShaderManager mShaderManager;
    SoundManager mSoundManager;
    WindowManager mWindowManager;
    std::vector<std::shared_ptr<SceneView<Components...>>> mScenes;
    std::vector<std::shared_ptr<SceneView<Components...>>> mNewScenes;

    // For debugging - pause and step the engine
    bool running, step;
    int debug;
};

template <typename... Components>
ECSEngine<Components...>::ECSEngine(unsigned int width, unsigned int height,
                                    const std::string& name)
    : mWindowManager(width, height, name) {}

template <typename... Components>
ECSEngine<Components...>::~ECSEngine() {}

template <typename... Components>
void ECSEngine<Components...>::Run() {
    auto window = mWindowManager.GetWindow();
    std::cout << "ECSEngine::Run()\n";
    while (window->isOpen()) {
        // Clear window for new frame
        window->clear(sf::Color::Black);
        mSystemManager.Run(this, nullptr);  // TODO: Implement scene handling and add in place of nullptr
        // Display window
        window->display();
    }

    // Draw window
    window->clear(sf::Color::Black);
    window->display();
    //TODO: We may need to handle scenes here so this part may not be done
}

template <typename... Components>
bool ECSEngine<Components...>::ProcessEvents() {
    return true;
}

template <typename... Components>
void ECSEngine<Components...>::DebugDraw() {}

}  // namespace ECSEngine
