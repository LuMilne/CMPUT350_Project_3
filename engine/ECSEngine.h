#pragma once

#include <functional>
#include <stdexcept>
#include <utility>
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
        if(!mScenes.empty()) return mScenes.back();
        return nullptr;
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
        if(!mScenes.empty()) mScenes.pop_back();
	}

    /**
     * @brief Clears the Scene stack and begins a new iteration of the core gameplay loop
     */
    void Restart()
    {
        if (!mGameSceneFactory) {
            throw std::logic_error("ECSEngine: game scene factory was not set");
        }
        auto coreGame = mGameSceneFactory();
        if (!coreGame) {
            throw std::logic_error("ECSEngine: game scene factory returned an empty scene");
        }
        mNewScenes.clear();
        mScenes.clear();
        mScenes.push_back(std::move(coreGame));
    }
    using ScenePtr = std::shared_ptr<SceneView<Components...>>;
    using SceneFactory = std::function<ScenePtr()>;

    /**
     * @brief Stores a callback function to run makeGameScene from main.cpp
     * 
     * @param factory the callback function
     * 
     * @note see About.txt for AI use in implementing this function
     */
    void SetGameSceneFactory(SceneFactory factory) {
        if (!factory) {
            throw std::invalid_argument("ECSEngine: game scene factory must be callable");
        }
        mGameSceneFactory = std::move(factory);
    }

    /**
     * @brief Stores a callback function to run makePauseScene from main.cpp
     * 
     * @param factory the callback function
     * 
     * @note see About.txt for AI use in implementing this function
     */
    void SetPauseSceneFactory(SceneFactory factory) {
        if (!factory) {
            throw std::invalid_argument("ECSEngine: pause scene factory must be callable");
        }
        mPauseSceneFactory = std::move(factory);
    }

private:
    bool ProcessEvents();
    void DebugDraw();

    SceneFactory mGameSceneFactory;
    SceneFactory mPauseSceneFactory;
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

/**
 * @brief Runs the Scene stack and manipulates it according to their return values
 */
template <typename... Components>
void ECSEngine<Components...>::Run() {
    auto window = mWindowManager.GetWindow();
    std::cout << "ECSEngine::Run()\n";
    // Stage first scene
    if(mNewScenes.empty()) {
        std::cerr << "ERROR[ECSEngine::Run]: No scenes were loaded.\n";
        return;
    }
    mScenes.push_back(std::move(mNewScenes.back()));
    mNewScenes.pop_back();
    auto scene = GetScene();
    // Run scenes
    while (window->isOpen() && scene) {
        // Add any new scenes to the top of the stack
        while(!mNewScenes.empty()) {
            mScenes.push_back(std::move(mNewScenes.back()));
            mNewScenes.pop_back();
            scene = GetScene();
        }
        window->clear(sf::Color::Black);
        // Run scene on the top of the stack for one frame
        const auto response = scene->DoOneFrame(this);
        if(response == kSceneDone) {
            // Remove a scene when it is done
            PopScene();
            scene = GetScene();
        }
        else if(response == kSceneRestart) {
            Restart();
            scene = GetScene();
        }
        else if(response == kScenePause) {
            if (!mPauseSceneFactory) {
                throw std::logic_error("ECSEngine: pause scene factory was not set");
            }
            auto pauseScene = mPauseSceneFactory();
            if (!pauseScene) {
                throw std::logic_error("ECSEngine: pause scene factory returned an empty scene");
            }
            AddScene(std::move(pauseScene));
        }
        window->display();
    }
}

template <typename... Components>
bool ECSEngine<Components...>::ProcessEvents() {
    return true;
}

template <typename... Components>
void ECSEngine<Components...>::DebugDraw() {}

}  // namespace ECSEngine
