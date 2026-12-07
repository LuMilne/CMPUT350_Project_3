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
    kSceneContinue, kSceneDone
};
template <typename... Components>
class SceneView {
public:
    virtual EntityManager<Components...> &GetEntityManager() = 0;
    virtual WindowManager &GetWindowManager() = 0;
    virtual SystemManager<Components...> &GetSystemManager() = 0;
    virtual tSceneReturn DoOneFrame(EngineView<Components...> *engine) = 0;
};

template <typename... Components>
class ECSScene : public SceneView<Components...>
{
public:
    EntityManager<Components...> &GetEntityManager() override
    {
        return mEntityManager;
    }
    WindowManager &GetWindowManager() override
    {
        return mWindowManager;
    }
    SystemManager<Components...> &GetSystemManager() override
    {
        return mSystemManager;
    }
    [[nodiscard]] tSceneReturn DoOneFrame(EngineView<Components...> *engine) override
    {
        if (mSystemManager.Run(engine, this) == kExit)
            return kSceneDone;
        return kSceneContinue;
    }
private:
    template <typename... T>
    friend class ECSEngine;
    ECSScene(WindowManager &windowManager)
    :mWindowManager(windowManager.GetWindow())
    {}
    EntityManager<Components...> mEntityManager;
    SystemManager<Components...> mSystemManager;
    WindowManager mWindowManager;
};
}
