#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <functional>

#include "AnimationComponent.h"
#include "AnimationSystem.h"
#include "CameraComponent.h"
#include "CameraSystem.h"
#include "CollisionComponent.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "ECSEngine.h"
#include "EntityManager.h"
#include "GravitySystem.h"
#include "InputComponent.h"
#include "InputSystem.h"
#include "LifetimeSystem.h"
#include "LocationComponent.h"
#include "MapParser.h"
#include "MenuSystem.h"
#include "MathUtil.h"
#include "MovementSystem.h"
#include "ScoreComponent.h"
#include "ScoreSystem.h"
#include "SpawnComponent.h"
#include "SpawnSystem.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SpriteSystem.h"
#include "MapParser.h"
#include "ShaderManager.h"

namespace fs = std::filesystem;

/**
 * @brief Searches for 'assets' directory, starting from working directory and moving up until project directory is searched
 *
 * @throws runtime_error if no 'assets' directory is found from .exe directory to project directory.
 * @returns path to 'assets' directory
 */
std::string getAssetPath() {
    try {
        // Get current working directory
        fs::path currentDir = fs::current_path();
        // Search for asset directory
        while(!currentDir.empty()) {
            // Attempt to get ./assets from current directory
            fs::path checkDir = currentDir / "assets";
            if(fs::exists(checkDir)) {  // return path if found
                return (checkDir / "").string();
            }

            // If assets directory is not found
            // Throw error if at project root directory
            if(currentDir.filename().string() == "CMPUT350-Project3") {
                break;
            }
            // Otherwise move up one directory and repeat
            currentDir = currentDir.parent_path();
        }
        throw std::runtime_error("Assets directory not found");
    }
    catch(std::runtime_error e) {
        std::cerr << e.what();
    }
}

std::string gResourcePath = getAssetPath();

#define COMPONENTS                                                                             \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::CollisionComponent, \
        ECSEngine::SpriteComponent, ECSEngine::SpawnComponent, ECSEngine::CameraComponent,     \
        ECSEngine::CameraFollower, ECSEngine::InputComponent, ECSEngine::GravityComponent,     \
        ECSEngine::CameraShake, ECSEngine::ScoreComponent, ECSEngine::RespawnComponent,         \
        ECSEngine::AnimationComponent, ECSEngine::LifetimeComponent
using Engine = ECSEngine::ECSEngine<COMPONENTS>;

/**
     * @brief Builds the map from out .map files
     *
     * @param scene our current scene
     * @param file the file we want to load
     * @param worldMapCenter Center point for parallax
     *
     *@returns bool for if map was loaded or not
     * @note Chooses how to load each map based off dictionaries.
     */
bool LoadMap(std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> scene, const std::string& file,
             ECSEngine::Point2D* worldMapCenter = nullptr) {

    ECSEngine::MapData background;
    ECSEngine::MapData foreground;

    ECSEngine::EntityManager<COMPONENTS>& entityManager = scene->GetEntityManager();
    ECSEngine::SpriteManager& spriteManager = scene->GetSpriteManager();

    try {
        if (!ECSEngine::ParseMap(gResourcePath, file, background)) {
            std::cout << "gResourcePath: " << gResourcePath << '\n';
            throw std::runtime_error("Failed to load map at path: " + gResourcePath + "sky.map");
        }
    }
    catch(const std::runtime_error e) {
        std::cerr << e.what();
        return false;
    }

    try {
        if (!ECSEngine::ParseMap(gResourcePath, file, foreground)) {
            std::cout << "gResourcePath: " << gResourcePath << '\n';
            throw std::runtime_error("Failed to load map at path: " + gResourcePath + "world.map");
        }
    }
    catch(const std::runtime_error e) {
        std::cerr << e.what();
        return false;
    }

    if (worldMapCenter != nullptr) {
        *worldMapCenter = ECSEngine::Point2D(
            foreground.otlx + foreground.ogw * foreground.ow / 2.f,
            foreground.otly + foreground.ogh * foreground.oh / 2.f
        );
    }

    // Register parsed texture information into sprites
    for (auto& it: background.entries) {
        it.second.id = spriteManager.RegisterTexture(it.second.path, it.second.source);
    }
    for (auto& it: foreground.entries) {
        it.second.id = spriteManager.RegisterTexture(it.second.path, it.second.source);
    }


    //Background creation
    if (file == "sky.map") {
        {
            int rowsY = 0;
            for (auto it: background.rows) {
                int rowsX = 0;
                for (char c : it) {

                    std::string name = "tile" + std::to_string(rowsX) + "x" + std::to_string(rowsY);
                    auto tile = entityManager.CreateEntity(name);
                    entityManager.AddComponent<ECSEngine::LocationComponent>(tile, ECSEngine::LocationComponent({background.otlx + rowsX * background.ow, background.otly + rowsY * background.oh}));

                    ECSEngine::EntityID texID{};
                    bool textureFound = false;
                    for (auto &e : background.entries) {
                        if (c == e.first) {
                            texID = e.second.id;
                            textureFound = true;
                        }
                    }
                    if(!textureFound) {
                        std::cerr << "ERROR[main]: No texture is defined for sky map character '" << c << "'.\n";
                        return false;
                    }

                    ECSEngine::SpriteComponent spriteComponent(texID, ECSEngine::Rect({0,0}, background.ow, background.oh), true);
                    if (c != 'w' && c != 'b') {
                        spriteComponent.currLayer = 1;
                    }if (c == 'v'){
                        spriteComponent.currLayer = 2;
                    }else {
                        spriteComponent.currLayer = 0;
                    }
                    entityManager.AddComponent<ECSEngine::SpriteComponent>(tile, spriteComponent);


                    rowsX++;
                }
                rowsY++;
            }
        }
    }
    //Foreground creation
    if (file == "world.map") {
        const auto stars = spriteManager.RegisterTexture(
        gResourcePath + "spritesheet-tiles-default.png", ECSEngine::Rect({960, 192}, 64, 64));

        {
            int rowsY = 0;
            for (auto it: foreground.rows) {
                int rowsX = 0;
                for (char c : it) {
                    if (c == '.') {
                        rowsX++;
                        continue;
                    }
                    std::string name = "tile" + std::to_string(rowsX) + "x" + std::to_string(rowsY);
                    auto tile = entityManager.CreateEntity(name);
                    entityManager.AddComponent<ECSEngine::LocationComponent>(tile, ECSEngine::LocationComponent({foreground.otlx + rowsX * foreground.ow, foreground.otly + rowsY * foreground.oh}));

                    ECSEngine::EntityID texID{};
                    bool textureFound = false;
                    ECSEngine::CollisionComponent colision{};
                    colision.doesDamage = 0;
                    colision.staticEntity = 1;

                    for (auto &e : foreground.entries) {
                        if (c == e.first) {
                            texID = e.second.id;
                            textureFound = true;
                            if (c == 'S') {
                                //Makes Spawner
                                ECSEngine::SpawnComponent spawn{};
                                spawn.spawnTextureID = stars;
                                spawn.timeToNextSpawn = 60;
                                spawn.timeBetweenSpawns = 120;
                                spawn.totalSpawns = 999999;
                                spawn.spawnType = "stars";
                                entityManager.AddComponent<ECSEngine::SpawnComponent>(tile, spawn);

                                colision.staticEntity = 0;
                                continue;
                            } if (c == 'x') {
                                colision.doesDamage = 1;
                            }

                            if (c == 's') {
                                ECSEngine::MovementComponent movement{0};
                                entityManager.AddComponent<ECSEngine::MovementComponent>(tile, movement);

                                colision.staticEntity = 0;
                            }
                            //Sets the entities colision box
                            colision.collisionBox = e.second.bounds;
                            colision.previousCollisionBox = e.second.bounds;
                        }
                    }

                    if(!textureFound) {
                        std::cerr << "ERROR[main]: No texture is defined for world map character '" << c << "'.\n";
                        return false;
                    }

                    entityManager.AddComponent<ECSEngine::CollisionComponent>(tile, colision);

                    ECSEngine::SpriteComponent spriteComponent(texID, ECSEngine::Rect({0,0}, foreground.ow, foreground.oh), true);

                    spriteComponent.currLayer = 3;

                    entityManager.AddComponent<ECSEngine::SpriteComponent>(tile, spriteComponent);

                    rowsX++;
                }
                rowsY++;
            }
        }
    }
    return true;
}

//Make Player entity
/**
     * @brief Builds our player entity
     *
     * @param entityManager our entity manager
     * @param spriteManager our sprite manager
     *
     * @returns The entityId for our player entity
     */
ECSEngine::EntityID makePlayer(ECSEngine::EntityManager<COMPONENTS>& entityManager, ECSEngine::SpriteManager& spriteManager) {
    auto player = entityManager.CreateEntity("player");

    auto texture = spriteManager.RegisterTexture(gResourcePath + "spritesheet-characters-default.png", ECSEngine::Rect({0,640}, 128, 128));
    float playerScale = 0.7f;
    ECSEngine::SpriteComponent spriteComponent;
    spriteComponent.textureID = texture;
    spriteComponent.bounds = ECSEngine::Rect({0,0}, 128 * playerScale, 128* playerScale);
    spriteComponent.worldSpace = true;
    spriteComponent.shaderName = "playerShader";
    entityManager.AddComponent<ECSEngine::SpriteComponent>(player, spriteComponent);

    ECSEngine::CollisionComponent collisionComponent{};
    collisionComponent.collisionBox = ECSEngine::Rect({20 * playerScale,25 * playerScale}, 90 * playerScale, 100 * playerScale);
    collisionComponent.previousCollisionBox = collisionComponent.collisionBox;
    collisionComponent.staticEntity = 0;
    entityManager.AddComponent<ECSEngine::CollisionComponent>(player, collisionComponent);

    ECSEngine::LocationComponent locationComponent{{448, 1472}};
    entityManager.AddComponent<ECSEngine::LocationComponent>(player, locationComponent);

    ECSEngine::MovementComponent movementComponent{{0, 0}};
    entityManager.AddComponent<ECSEngine::MovementComponent>(player, movementComponent);

    ECSEngine::RespawnComponent respawnComponent{{768, 512}};
    entityManager.AddComponent<ECSEngine::RespawnComponent>(player, respawnComponent);

    ECSEngine::GravityComponent gravityComponent{{0.f, 2.f}};
    entityManager.AddComponent<ECSEngine::GravityComponent>(player, gravityComponent);

    ECSEngine::InputComponent inputComponent{player};
    inputComponent.lastDash = 0;
    entityManager.AddComponent<ECSEngine::InputComponent>(player, inputComponent);

    ECSEngine::LifetimeComponent lifetimeComponent{1800};
    entityManager.AddComponent<ECSEngine::LifetimeComponent>(player, lifetimeComponent);

    ECSEngine::AnimationComponent animationComponent{};
    auto jumpTexture = spriteManager.RegisterTexture(gResourcePath + "spritesheet-characters-default.png", ECSEngine::Rect({0,0}, 128, 128));
    auto jumpStartStopTexture = spriteManager.RegisterTexture(gResourcePath + "spritesheet-characters-default.png", ECSEngine::Rect({0,768}, 128, 128));
    auto runRightTexture1 = spriteManager.RegisterTexture(gResourcePath + "spritesheet-characters-default.png", ECSEngine::Rect({0,128}, 128, 128));
    auto runRightTexture2 = spriteManager.RegisterTexture(gResourcePath + "spritesheet-characters-default.png", ECSEngine::Rect({0,256}, 128, 128));
    auto runRightTexture3 = spriteManager.RegisterTexture(gResourcePath + "spritesheet-characters-default.png", ECSEngine::Rect({0,384}, 128, 128));

    animationComponent.animations["jump"].frames.push_back(jumpTexture);
    animationComponent.animations["jumpStartStop"].frames.push_back(jumpStartStopTexture);
    animationComponent.animations["run"].frames.push_back(runRightTexture1);
    animationComponent.animations["run"].frames.push_back(runRightTexture2);
    animationComponent.animations["run"].frames.push_back(runRightTexture3);
    animationComponent.animations["normal"].frames.push_back(texture);
    entityManager.AddComponent<ECSEngine::AnimationComponent>(player, animationComponent);

    return player;
}

std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> makeGameScene(Engine* engine) {
    std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> coreGame = engine->MakeScene();

    ECSEngine::EntityManager<COMPONENTS>& entityManager = coreGame->GetEntityManager();
    ECSEngine::SpriteManager& spriteManager = coreGame->GetSpriteManager();

    // Load shader
    ECSEngine::ShaderManager& shaderManager = coreGame->GetShaderManager();
    shaderManager.RegisterShader(
        gResourcePath + "main.vert",
        gResourcePath + "main.frag",
        "coreShader"
    );
    shaderManager.RegisterShader(
        gResourcePath + "main.vert",
        gResourcePath + "decay.frag",
        "playerShader"
    );

    // Load sounds
    auto& soundManager = coreGame->GetSoundManager();
    for (std::string name : {"error_008", "footstep_grass_003", "footstep_snow_001",
        "laserLarge_000", "sfx_gem", "sfx_jump", "sfx_jump-high"}) {
        soundManager.RegisterSound(gResourcePath + name + ".ogg", name);
        }

    // Load maps
    if (!LoadMap(coreGame,"sky.map")) {
        std::cerr << "ERROR[main::makeGameScene] Failed to load 'sky.map'.\n";
        return nullptr;
    }
    ECSEngine::Point2D worldMapCenter;
    if (!LoadMap(coreGame, "world.map", &worldMapCenter)) {
        std::cerr << "ERROR[main::makeGameScene] Failed to load 'world.map'.\n";
        return nullptr;
    }

    // Place player
    auto player = makePlayer(entityManager, spriteManager);

    // Setup score component
    ECSEngine::ScoreComponent score{};
    score.score = 0;

    for (int i = 0; i < 10; i++) {
        score.digitTextureID[i] = spriteManager.RegisterTexture(
            gResourcePath + "spritesheet-tiles-default.png",
            ECSEngine::Rect(ECSEngine::Point2D(832, 832 - 64 * i), 64.0f, 64.0f)
        );
    }
    for (int i = 0; i < 3; i ++) {
        std::string scoreName = "ScoreEntity" + std::to_string(i);
        score.digitID[i] = entityManager.CreateEntity(scoreName);
        entityManager.AddComponent<ECSEngine::SpriteComponent>(score.digitID[i], ECSEngine::SpriteComponent(score.digitTextureID[0], ECSEngine::Rect({0, 0}, 64, 64), false));
        //Get sprite set location
        entityManager.AddComponent<ECSEngine::LocationComponent>(score.digitID[i], ECSEngine::LocationComponent(ECSEngine::Point2D({0 + 40 * i, 0})));
    }

    auto scoreEntity = entityManager.CreateEntity("Score");
    entityManager.AddComponent<ECSEngine::ScoreComponent>(scoreEntity, score);

    // Setup Camera
    auto cameraEntity = entityManager.CreateEntity("Camera");
    const auto playerLoc = entityManager.GetComponent<ECSEngine::LocationComponent>(player);
    ECSEngine::CameraComponent camera{};
    camera.position = ECSEngine::Point2D(playerLoc.loc.x, playerLoc.loc.y - 128);
    camera.speed = 0;
    entityManager.AddComponent<ECSEngine::CameraComponent>(cameraEntity, camera);
    entityManager.AddComponent<ECSEngine::CameraFollower>(cameraEntity, ECSEngine::CameraFollower{player});


    // Add all systems
    auto& sm = coreGame->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::AnimationSystem<COMPONENTS>>());
    auto spriteSystem = std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>();
    spriteSystem->SetParallaxCenter(worldMapCenter);
    sm.AddSystem(std::move(spriteSystem));
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::LifetimeSystem<COMPONENTS>>());

    return coreGame;
}

std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> makeStartScene(Engine* engine) {
    std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> startMenu = engine->MakeScene();

    auto& sm = startMenu->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::StartSystem<COMPONENTS>>(gResourcePath));

    return startMenu;
}

std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> makePauseScene(Engine* engine) {
    std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> pauseMenu = engine->MakeScene();

    auto& sm = pauseMenu->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::MenuSystem<COMPONENTS>>(gResourcePath));

    return pauseMenu;
}

int main(int argc, char* argv[]) {
    if (argc >= 3 && argv[1] == std::string("-path")) {
        gResourcePath = argv[2];
    }
    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << gResourcePath << "\n";

    // Engine test code
    Engine engine(1024, 768, "Test Engine");

    engine.SetGameSceneFactory([&engine] {
        return makeGameScene(&engine);
    });
    engine.SetPauseSceneFactory([&engine] {
        return makePauseScene(&engine);
    });

    // Set initial scene stack
    engine.AddScene(makeStartScene(&engine));
    engine.AddScene(makeGameScene(&engine));

    engine.Run();
    return 0;
}
