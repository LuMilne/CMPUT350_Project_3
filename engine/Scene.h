#pragma once
//#include "ECSEngine.h"
/*
 - Scenes run the gameplay loop instead of ECSEngine
 - Scenes allow different parts of the game to be coded independently
 - Scenes have their own managers (as ECSEngine did in Project 2)
 - Scenes will have 2 additional managers: ShaderManager and SystemManager
 - Scenes for different parts may have additional requirements
   - Implementing additional function by interfaces is allowed
*/
namespace ECSEngine {
enum tSceneReturn {
    kSceneContinue, kSceneDone, kSceneRestart, kScenePause
};
template <typename... Components>
class SceneView {
public:
    virtual EntityManager<Components...> &GetEntityManager() = 0;
    virtual WindowManager &GetWindowManager() = 0;
    virtual SystemManager<Components...> &GetSystemManager() = 0;
    virtual SpriteManager &GetSpriteManager() = 0;
    virtual SoundManager &GetSoundManager() = 0;
    virtual ShaderManager &GetShaderManager() = 0;
    virtual tSceneReturn DoOneFrame(EngineView<Components...> *engine) = 0;
};

template <typename... Components>
class ECSScene : public SceneView<Components...>
{
public:
    EntityManager<Components...> &GetEntityManager() override { return mEntityManager; }
    WindowManager &GetWindowManager() override { return mWindowManager; }
    SystemManager<Components...> &GetSystemManager() override { return mSystemManager; }
    SpriteManager &GetSpriteManager() override { return mSpriteManager; }
    SoundManager& GetSoundManager() override { return mSoundManager; }
    ShaderManager& GetShaderManager() override { return mShaderManager; }

    /**
     * @brief runs a frame of the scene and reports status
     * 
     * @param engine the ECSEngine managing this Scene
     * 
     * @returns kSceneContinue if this Scene continues to run, or another status if Scene must change
     */
    [[nodiscard]] tSceneReturn DoOneFrame(EngineView<Components...> *engine) override
    {
        auto response = mSystemManager.Run(engine, this);
        if(response == kExit) return kSceneDone;
        else if(response == kRestart) return kSceneRestart;
        else if(response == kPause) return kScenePause;
        return kSceneContinue;
    }
    /**
     * @brief runs this Scene continuously
     * 
     * @param engine the ECSEngine managing this Scene
     * 
     * @returns Scene status when scene must change
     */
    tSceneReturn Run(EngineView<Components...> *engine)
    {
        auto window = mWindowManager.GetWindow();
        tSceneReturn response = kSceneContinue;
        std::cout << "ECSEngine::Run()\n";
        while (window->isOpen() && response == kSceneContinue) {
            // Clear window for new frame
            window->clear(sf::Color::Black);
            // Run core loop
            response = mSystemManager.Run(engine, this);
            // Display window
            window->display();
        }

        // Draw window
        window->clear(sf::Color::Black);
        window->display();
        return response;
    }
private:
    template <typename... T>
    friend class ECSEngine;
    ECSScene(WindowManager &windowManager) :mWindowManager(windowManager) {}
    EntityManager<Components...> mEntityManager;
    SystemManager<Components...> mSystemManager;
    SpriteManager mSpriteManager;
    SoundManager mSoundManager;
    ShaderManager mShaderManager;
    WindowManager& mWindowManager;
};
}
