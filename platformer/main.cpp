#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "CameraSystem.h"
#include "CollisionComponent.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "ECSEngine.h"
#include "EnemyAISystem.h"
#include "EnemyComponent.h"
#include "EntityManager.h"
#include "GameStateSystem.h"
#include "GravitySystem.h"
#include "HealthComponent.h"
#include "HealthSystem.h"
#include "InputComponent.h"
#include "InputSystem.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "MenuSystem.h"
#include "MovementSystem.h"
#include "ProjectileComponent.h"
#include "ProjectileSystem.h"
#include "ScoreComponent.h"
#include "ScoreSystem.h"
#include "ShooterComponent.h"
#include "ShootSystem.h"
#include "SpawnComponent.h"
#include "SpawnSystem.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SpriteSystem.h"
#include "TextComponent.h"
#include "TextSystem.h"

std::string gResourcePath = "../assets/";
#define COMPONENTS                                                                             \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::CollisionComponent, \
        ECSEngine::SpriteComponent, ECSEngine::SpawnComponent, ECSEngine::CameraComponent,     \
        ECSEngine::CameraFollower, ECSEngine::InputComponent, ECSEngine::GravityComponent,     \
        ECSEngine::CameraShake, ECSEngine::ScoreComponent, ECSEngine::RespawnComponent, \
        ECSEngine::ShooterComponent, ECSEngine::HealthComponent, ECSEngine::EnemyComponent, \
        ECSEngine::ProjectileComponent, ECSEngine::TextComponent, ECSEngine::HeartComponent
using Engine = ECSEngine::ECSEngine<COMPONENTS>;
using Scene = ECSEngine::SceneView<COMPONENTS>;
using View = ECSEngine::EngineView<COMPONENTS>;
using MenuActions = ECSEngine::MenuSystem<COMPONENTS>::tMenuActions;

struct mapTile {
    std::string symbol;
    std::string path;
    ECSEngine::Rect loc;
    ECSEngine::Rect box;
};

void LoadMap(View& engine, Scene& scene, const std::string& path, const std::string& file,
             const ECSEngine::SpriteID starId, const int parallaxLayer=128) {
    auto& em = scene.GetEntityManager();
    auto& sm = engine.GetSpriteManager();

    std::ifstream loadedMap(path + file);

    if (!loadedMap.is_open()) {
        std::cout << "Error loading map" << std::endl;
        return;
    }

    int mapType;
    std::unordered_map<char, mapTile> tiles;
    std::unordered_map<char, ECSEngine::SpriteID> spriteIds;

    // Getting first line (the mapType)
    std::string line;
    std::getline(loadedMap, line);
    std::istringstream iss(line);
    std::string skip;
    iss >> skip >> mapType;

    // Getting the tiles
    while (std::getline(loadedMap, line)) {
        iss = std::istringstream(line);

        std::string symbol, filePath;
        mapTile tile;

        iss >> symbol;

        if (symbol == "map") {
            break;
        }  // Have all the tiles collected

        iss >> filePath;

        float x, y, w, h;

        iss >> x >> y >> w >> h;

        tile.loc.topLeft = {x, y};
        tile.loc.width = w;
        tile.loc.height = h;

        if (mapType == 2) {
            float x2, y2, w2, h2;
            iss >> x2 >> y2 >> w2 >> h2;

            tile.box.topLeft = {x2, y2};
            tile.box.width = w2;
            tile.box.height = h2;
        }

        tile.path = path + filePath;
        tile.symbol = symbol;

        tiles[symbol[0]] = tile;
        spriteIds[symbol[0]] = sm.RegisterTexture(tile.path, tile.loc);
    }

    // Set up map origin
    float oLeft, oTop, tWidth, tHeight;
    int rows, cols;
    iss >> skip >> oLeft >> oTop >> skip >> tWidth >> tHeight >> skip >> cols >> rows;

    // Register entities
    for (int row = 0; row < rows; ++row) {
        std::getline(loadedMap, line);
        for (int col = 0; col < cols; ++col) {
            char symbol = line[col];

            if (symbol == '.' || spriteIds.count(symbol) == 0) {
                continue;
            }  // nothing here

            ECSEngine::Point2D pos = {oLeft + col * tWidth, oTop + row * tHeight};

            ECSEngine::EntityID id = em.CreateEntity("tile");
            em.AddComponent(id, ECSEngine::LocationComponent{pos});
            em.AddComponent(
                id, ECSEngine::SpriteComponent{spriteIds[symbol],
                                               ECSEngine::Rect{{0, 0}, tWidth, tHeight}, true, parallaxLayer});
            
            if (mapType == 2) {
                ECSEngine::CollisionComponent c{};
                c.staticEntity = 1;
                c.collisionBox = tiles[symbol].box;
                c.previousCollisionBox = c.collisionBox;
                c.previousCollisionBox.topLeft += pos;

                if (symbol == 'x') {
                    c.doesDamage = 1;
                }

                em.AddComponent(id, c);
            }

            if (symbol == 'S') {  // spawner
                em.AddComponent(id, ECSEngine::SpawnComponent{id, "star", starId, 60, 120, 20});
            }
        }
    }
}

std::shared_ptr<Scene> MakeMenuScene(View& engine);
std::shared_ptr<Scene> MakeGameScene(View& engine);
std::shared_ptr<Scene> MakePauseScene(View& engine);
std::shared_ptr<Scene> MakeGameOverScene(View& engine);
std::shared_ptr<Scene> MakeWinScene(View& engine);

/**
 * Add a line of screen-space text to a scene.
 */
void AddText(Scene& scene, const std::string& text, ECSEngine::Point2D position,
             unsigned int size) {
    auto& em = scene.GetEntityManager();
    auto textId = em.CreateEntity("text");
    em.AddComponent(textId, ECSEngine::TextComponent{text, position, size});
}

/**
 * Build a scene with a few lines of text and keys that change scenes.
 * Used by the menu, pause, game over, and win scenes.
 */
std::shared_ptr<Scene> MakeTextScene(View& engine,
                                     const std::vector<std::pair<std::string, unsigned int>>& lines,
                                     MenuActions actions) {
    auto scene = engine.MakeScene();
    auto& em = scene->GetEntityManager();
    auto& sm = scene->GetSystemManager();

    // the engine only delivers keys to InputComponents
    auto inputId = em.CreateEntity("menuInput");
    em.AddComponent(inputId, ECSEngine::InputComponent(inputId));

    float y = 250.f;
    for (auto& [text, size] : lines) {
        AddText(*scene, text, {300.f, y}, size);
        y += size + 30.f;
    }

    sm.AddSystem(std::make_unique<ECSEngine::MenuSystem<COMPONENTS>>(actions));
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(gResourcePath + "DejaVuSans.ttf"));
    return scene;
}

std::shared_ptr<Scene> MakeMenuScene(View& engine) {
    return MakeTextScene(engine, {{"Wizard Game", 64}, {"Enter: start    Esc: quit", 28}},
                         {{ECSEngine::Key::Enter, [](View* e) { e->AddScene(MakeGameScene(*e)); }},
                          {ECSEngine::Key::Escape, [](View* e) { e->PopScene(); }}});
}

std::shared_ptr<Scene> MakePauseScene(View& engine) {
    auto scene = MakeTextScene(engine, {{"Paused", 64}, {"Esc: resume    Q: main menu", 28}},
                               {{ECSEngine::Key::Escape, [](View* e) { e->PopScene(); }},
                                {ECSEngine::Key::Q, [](View* e) {
                                     e->PopScene();
                                     e->PopScene();
                                 }}});
    scene->SetMode(ECSEngine::kSceneOverlayPause);
    return scene;
}

std::shared_ptr<Scene> MakeGameOverScene(View& engine) {
    return MakeTextScene(engine, {{"Game Over", 64}, {"Enter: retry    Esc: main menu", 28}},
                         {{ECSEngine::Key::Enter, [](View* e) {
                               e->PopScene();
                               e->PopScene();
                               e->AddScene(MakeGameScene(*e));
                           }},
                          {ECSEngine::Key::Escape, [](View* e) {
                               e->PopScene();
                               e->PopScene();
                           }}});
}

std::shared_ptr<Scene> MakeWinScene(View& engine) {
    return MakeTextScene(engine, {{"You Win!", 64}, {"Enter: main menu", 28}},
                         {{ECSEngine::Key::Enter, [](View* e) {
                             e->PopScene();
                             e->PopScene();
                         }}});
}

std::shared_ptr<Scene> MakeGameScene(View& engine) {
    auto gameScene = engine.MakeScene();
    auto& em = gameScene->GetEntityManager();
    auto& spriteM = engine.GetSpriteManager();
    auto& sm = gameScene->GetSystemManager();
    auto starSpriteId = spriteM.RegisterTexture(gResourcePath + "spritesheet-tiles-default.png",
                                                {{640, 320}, 64, 64});

    // Load maps
    LoadMap(engine, *gameScene, gResourcePath, "sky.map", starSpriteId, 64);
    LoadMap(engine, *gameScene, gResourcePath, "world.map", starSpriteId);

    // Place player
    ECSEngine::Point2D playerSpawn({832, 512});

    auto playerSprite = spriteM.RegisterTexture(
        gResourcePath + "spritesheet-characters-default.png", {{0, 0}, 128, 128});

    auto playerId = em.CreateEntity("player");
    em.AddComponent(playerId, ECSEngine::LocationComponent{playerSpawn});
    em.AddComponent(playerId, ECSEngine::MovementComponent{{0, 0}});
    em.AddComponent(playerId, ECSEngine::GravityComponent{{0.f, 0.5f}, 0});

    ECSEngine::CollisionComponent playerC{};
    playerC.staticEntity = 0;
    playerC.collisionBox = {{18, 20}, 61, 76};
    playerC.previousCollisionBox = playerC.collisionBox;
    playerC.previousCollisionBox.topLeft += playerSpawn;
    em.AddComponent(playerId, playerC);

    em.AddComponent(playerId, ECSEngine::SpriteComponent{playerSprite, {{0, 0}, 96, 96}, true});
    em.AddComponent(playerId, ECSEngine::InputComponent(playerId));
    ECSEngine::ShooterComponent shooter{};
    shooter.entityId = playerId;
    em.AddComponent(playerId, shooter);
    em.AddComponent(playerId, ECSEngine::RespawnComponent{playerSpawn});

    // Temporary test exit, past the first tall wall
    ECSEngine::Point2D exitSpawn({2496, 584});
    auto exitSprite =
        spriteM.RegisterTexture(gResourcePath + "level/environment/flag.png", {{0, 0}, 281, 261});

    auto exitId = em.CreateEntity("exit");
    em.AddComponent(exitId, ECSEngine::LocationComponent{exitSpawn});

    ECSEngine::CollisionComponent exitC{};
    exitC.exit = 1;
    exitC.collisionBox = {{0, 0}, 128, 120};
    exitC.previousCollisionBox = exitC.collisionBox;
    exitC.previousCollisionBox.topLeft += exitSpawn;
    em.AddComponent(exitId, exitC);

    em.AddComponent(exitId, ECSEngine::SpriteComponent{exitSprite, {{0, 0}, 128, 120}, true});

    // Temporary test enemy
    ECSEngine::Point2D enemySpawn({1408, 480});
    auto enemySprite =
        spriteM.RegisterTexture(gResourcePath + "skeleton/warrior/walk.png", {{0, 0}, 128, 128});

    auto enemyId = em.CreateEntity("skeleton");
    em.AddComponent(enemyId, ECSEngine::LocationComponent{enemySpawn});
    em.AddComponent(enemyId, ECSEngine::MovementComponent{{0, 0}});
    em.AddComponent(enemyId, ECSEngine::GravityComponent{{0.f, 0.5f}, 0});

    ECSEngine::CollisionComponent enemyC{};
    enemyC.collisionBox = {{27, 30}, 92, 114};
    enemyC.previousCollisionBox = enemyC.collisionBox;
    enemyC.previousCollisionBox.topLeft += enemySpawn;
    em.AddComponent(enemyId, enemyC);

    em.AddComponent(enemyId, ECSEngine::SpriteComponent{enemySprite, {{0, 0}, 144, 144}, true});
    em.AddComponent(enemyId, ECSEngine::HealthComponent{enemyId, 3, 3});

    const int playerMaxHealth = 5; 

    ECSEngine::EnemyComponent enemy{};
    enemy.entityId = enemyId;
    enemy.detectRange = 400.f;
    enemy.speed = 3.f;
    enemy.contactDamage = 1;
    em.AddComponent(enemyId, enemy);
    em.AddComponent(playerId, ECSEngine::HealthComponent{playerId, playerMaxHealth, playerMaxHealth});

    // Place health ui
    auto heartSprite = 
        spriteM.RegisterTexture(gResourcePath + "level/collectables/life.png", {{0, 0}, 128, 128});

    for (int i = 0; i < playerMaxHealth; ++i) {
        auto heartId = em.CreateEntity("heart" + std::to_string(i));
        em.AddComponent(heartId, ECSEngine::HeartComponent{heartId, i});
        em.AddComponent(heartId, ECSEngine::SpriteComponent{heartSprite, {{0, 0}, 48, 48}, false, 200});
        em.AddComponent(heartId, ECSEngine::LocationComponent{{20.f + static_cast<float>(i) * 50.f, 20.f}});
    }


    // Projectile sprites (first frame of the magic sphere strip for now)
    auto boltSprite =
        spriteM.RegisterTexture(gResourcePath + "wizard/magic_sphere.png", {{0, 0}, 128, 128});
    auto heavySprite = boltSprite;

    // Place a star
    ECSEngine::Point2D starSpawn({512, 192});
    auto starId = em.CreateEntity("star");
    em.AddComponent(starId, ECSEngine::LocationComponent{starSpawn});
    em.AddComponent(starId, ECSEngine::MovementComponent{{0, 0}});

    ECSEngine::CollisionComponent starC{};
    starC.staticEntity = 0;
    starC.collisionBox = {{12, 13}, 40, 38};
    starC.previousCollisionBox = starC.collisionBox;
    starC.previousCollisionBox.topLeft += starSpawn;
    starC.collectable = 1;
    em.AddComponent(starId, starC);

    em.AddComponent(starId, ECSEngine::SpriteComponent{starSpriteId, {{0, 0}, 64, 64}, true});

    // Setup score component
    ECSEngine::ScoreComponent sc{};
    sc.score = 0;
    for (int i = 0; i < 10; ++i) {  // register score sprites
        auto score = spriteM.RegisterTexture(gResourcePath + "spritesheet-tiles-default.png",
                                             {{832, 832 - i * 64}, 64, 64});
        sc.digitTextureID[i] = score;
    }
    sc.digitID[0] = em.CreateEntity("scoreOnes");
    sc.digitID[1] = em.CreateEntity("scoreTens");
    sc.digitID[2] = em.CreateEntity("scoreHundreds");

    for (int i = 0; i < 3; ++i) {  // register components with score entities
        em.AddComponent(sc.digitID[i], ECSEngine::LocationComponent{{90 - i * 40, 80}});
        em.AddComponent(sc.digitID[i],
                        ECSEngine::SpriteComponent{sc.digitTextureID[0], {{0, 0}, 64, 64}, false});
    }
    em.AddComponent(playerId, sc);

    // Setup Camera
    auto camera = em.CreateEntity("camera");
    em.AddComponent(camera, ECSEngine::CameraFollower{playerId});
    // TODO: change the exclusion zones to not be hardcoded
    em.AddComponent(camera, ECSEngine::CameraComponent{{playerSpawn.x, 448.f},
                                                       1.f,
                                                       {{102.4f, 0.f}, 819.2f, 768},
                                                       {{307.2f, 0.f}, 409.6f, 768.f},
                                                       0.05f});

    // Add all systems
    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ShootSystem<COMPONENTS>>(boltSprite, heavySprite));
    sm.AddSystem(std::make_unique<ECSEngine::ProjectileSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::EnemyAISystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::HealthSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GameStateSystem<COMPONENTS>>(
        [](View* e) { e->AddScene(MakePauseScene(*e)); },
        [](View* e) { e->AddScene(MakeGameOverScene(*e)); },
        [](View* e) { e->AddScene(MakeWinScene(*e)); }));
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());

    return gameScene;
}


int main(int argc, char* argv[]) {
    if (argc >= 3 && argv[1] == std::string("-path")) {
        gResourcePath = argv[2];
    }
    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << gResourcePath << "\n";

    // Engine test code
    Engine engine(1024, 768, "Test Engine");

    // Load sounds
    auto& soundM = engine.GetSoundManager();
    soundM.RegisterSound(gResourcePath + "sfx_jump.ogg", "playerJump", 50.f);
    soundM.RegisterSound(gResourcePath + "sfx_gem.ogg", "starCollect", 50.f);
    soundM.RegisterSound(gResourcePath + "footstep_grass_003.ogg", "playerLand", 50.f);
    soundM.RegisterSound(gResourcePath + "footstep_snow_001.ogg", "wallSlide", 50.f);
    soundM.RegisterSound(gResourcePath + "error_008.ogg", "playerHurt", 50.f);

    engine.AddScene(MakeMenuScene(engine));
    engine.Run();
    return 0;
}
