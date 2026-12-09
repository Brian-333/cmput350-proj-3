#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "AnimationSetComponent.h"
#include "AnimationStateSystem.h"
#include "AuraComponent.h"
#include "AuraSystem.h"
#include "BreakableSystem.h"
#include "CameraSystem.h"
#include "CollisionComponent.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "ECSEngine.h"
#include "EnemyAISystem.h"
#include "EnemyComponent.h"
#include "EntityManager.h"
#include "FlockComponent.h"
#include "FlockSystem.h"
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
#include "ParticleComponent.h"
#include "ParticleSystem.h"
#include "ProjectileComponent.h"
#include "ProjectileSystem.h"
#include "ScoreComponent.h"
#include "ScoreSystem.h"
#include "ShootSystem.h"
#include "ShooterComponent.h"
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
        ECSEngine::CameraShake, ECSEngine::ScoreComponent, ECSEngine::RespawnComponent,        \
        ECSEngine::ShooterComponent, ECSEngine::HealthComponent, ECSEngine::EnemyComponent,    \
        ECSEngine::ProjectileComponent, ECSEngine::TextComponent, ECSEngine::HeartComponent,   \
        ECSEngine::AnimationSetComponent, ECSEngine::ParticleComponent,                        \
        ECSEngine::ParticleEmitterComponent, ECSEngine::AuraComponent, ECSEngine::FlockComponent
using Engine = ECSEngine::ECSEngine<COMPONENTS>;
using Scene = ECSEngine::SceneView<COMPONENTS>;
using View = ECSEngine::EngineView<COMPONENTS>;
using MenuActions = ECSEngine::MenuSystem<COMPONENTS>::tMenuActions;

// Written with help of Claude Code (Claude Opus 5.5).
// Prompts: "Change the map loader to read the new sprites and also change it to that it uses the
// new system for sprite packing", "Update the map loader and maps to use bounding box", and
// "Non collision objects should also be using boundbox reading so they may be able to remove the
// extra spaces for displaying". Covers MapLayout, MapInfo, MapTile, and LoadMap below.
/**
 * How a map's grid is laid out in the world.
 */
struct MapLayout {
    // World position of the top-left cell. For parallax layers (layer != 128) this is where the
    // layer sits when the camera's left edge is at world x = 0; it then scrolls at its layer's
    // rate.
    ECSEngine::Point2D origin{0, 0};
    float tileWidth = 64.f;  // World size of one grid cell
    float tileHeight = 64.f;
    // Source image pixels that span one cell's width. Every image in the map is scaled by
    // tileWidth / pixelsPerTile, so images larger than a tile (flags, guillotines) keep their size
    // relative to the ground tiles, and smaller ones (spikes) are not stretched.
    float pixelsPerTile = 128.f;
    int layer = 128;  // Sprite layer (parallax) for every tile in the map
};

/**
 * Things a map marks but does not create, for the caller to place.
 */
struct MapInfo {
    std::vector<ECSEngine::Point2D> playerSpawns;  // Bottom-left of each 'S' cell
    std::vector<ECSEngine::Point2D> enemySpawns;   // Bottom-left of each 'E' cell
    float width = 0.f;                             // World size of the grid
    float height = 0.f;
};

/**
 * One symbol from a map's legend.
 */
struct MapTile {
    ECSEngine::SpriteID sprite = 0;
    bool hasSprite = false;
    ECSEngine::Rect bounds;  // Sprite bounds relative to the cell's top-left
    ECSEngine::Rect box;     // Collision box relative to the cell's top-left
    bool collision = false;
    bool damage = false;
    bool breakable = false;  // Broken by projectiles (BreakableSystem drops coins)
    bool collectable = false;
    std::string description;
};

/**
 * Load a map file into a scene. The file starts with a legend:
 *
 *     SYMBOL  IMAGE                COLLISION DAMAGE BREAKABLE COLLECTABLE BOX_X BOX_Y BOX_W BOX_H
 * DESCRIPTION T       tiles/ground_02.png  1         0      0         0           0     0     128
 * 128   TOP_GROUND S                            0         0      0         0 SPAWN_POINT
 *
 * The IMAGE column may be empty (invisible walls, spawn points). The BOX columns are a rectangle in
 * source image pixels, relative to the image's top-left. Only that part of the image is packed
 * into the sprite sheet and drawn, so transparent margins are trimmed, and it is also the
 * collision box. Leave all four empty to use the whole image. For a symbol without an image the
 * box is the collision box relative to the cell's top-left (layout.pixelsPerTile pixels per cell),
 * and empty means the whole cell.
 * After a blank line, each following line is one row of the grid, one symbol per cell.
 *
 * Each image (or its box) is packed into the engine's sprite sheet and drawn at its own aspect
 * ratio, scaled by layout.tileWidth / layout.pixelsPerTile. The full image is centered
 * horizontally in its cell; a box keeps its horizontal place within the image but rests on the
 * bottom of the cell, so trimmed margins under an object do not leave it floating. Solid and
 * damaging tiles collide with their box, collectables become pick-ups (HEAL ones restore 1 hp
 * instead of adding score), and the GOAL symbol becomes the exit.
 *
 * @param engine The engine, used for its sprite manager.
 * @param scene The scene to add the tile entities to.
 * @param mapPath The path of the map file.
 * @param imageDir The directory the IMAGE column is relative to.
 * @param layout Where the grid goes in the world and how big its cells are.
 * @return The spawn points the map marks and its world size.
 */
MapInfo LoadMap(View& engine, Scene& scene, const std::string& mapPath, const std::string& imageDir,
                const MapLayout& layout = {}) {
    auto& em = scene.GetEntityManager();
    auto& sm = engine.GetSpriteManager();
    MapInfo info;

    std::ifstream loadedMap(mapPath);
    if (!loadedMap.is_open()) {
        std::cout << "Error loading map " << mapPath << std::endl;
        return info;
    }

    std::unordered_map<char, MapTile> tiles;
    const float scale = layout.tileWidth / layout.pixelsPerTile;

    // Legend: everything up to the first blank line after the header
    std::string line;
    bool seenLegend = false;
    while (std::getline(loadedMap, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream iss(line);
        std::vector<std::string> tokens;
        for (std::string token; iss >> token;) tokens.push_back(token);

        if (tokens.empty()) {
            if (seenLegend) break;  // blank line ends the legend
            continue;
        }
        seenLegend = true;
        if (tokens[0] == "SYMBOL") continue;  // column headers

        // symbol, optional image, 4 flags, optional box, optional description
        size_t i = 1;
        std::string image;
        if (i < tokens.size() && tokens[i].find('.') != std::string::npos) image = tokens[i++];
        if (tokens.size() < i + 4) {
            std::cout << "Bad legend line in " << mapPath << ": " << line << std::endl;
            continue;
        }

        MapTile tile;
        tile.collision = tokens[i] != "0";
        tile.damage = tokens[i + 1] != "0";
        tile.breakable = tokens[i + 2] != "0";
        tile.collectable = tokens[i + 3] != "0";
        i += 4;

        // Box: 4 numbers, or none
        auto isNumber = [](const std::string& s) {
            char* end = nullptr;
            std::strtof(s.c_str(), &end);
            return !s.empty() && *end == '\0';
        };
        bool hasBox = tokens.size() >= i + 4 && isNumber(tokens[i]) && isNumber(tokens[i + 1]) &&
                      isNumber(tokens[i + 2]) && isNumber(tokens[i + 3]);
        ECSEngine::Rect pixelBox;
        if (hasBox) {
            pixelBox = {{std::stof(tokens[i]), std::stof(tokens[i + 1])},
                        std::stof(tokens[i + 2]),
                        std::stof(tokens[i + 3])};
            i += 4;
        }
        if (tokens.size() > i) tile.description = tokens[i];

        if (!image.empty()) {
            const std::string imagePath = imageDir + image;
            sf::Vector2u size = sm.GetImageSize(imagePath);
            float imageLeft = (layout.tileWidth - static_cast<float>(size.x) * scale) / 2;
            if (!hasBox) {
                pixelBox = {{0, 0}, static_cast<float>(size.x), static_cast<float>(size.y)};
            }
            // Pack only the box, then draw it where it sits in the image horizontally, resting
            // on the bottom of the cell
            tile.sprite = sm.RegisterTexture(imagePath, pixelBox);
            tile.hasSprite = true;
            float w = pixelBox.width * scale;
            float h = pixelBox.height * scale;
            tile.bounds = {{imageLeft + pixelBox.topLeft.x * scale, layout.tileHeight - h}, w, h};
            tile.box = tile.bounds;
        } else {
            tile.bounds = {{0, 0}, layout.tileWidth, layout.tileHeight};
            tile.box = tile.bounds;
            if (hasBox) {
                tile.box = {{pixelBox.topLeft.x * scale, pixelBox.topLeft.y * scale},
                            pixelBox.width * scale,
                            pixelBox.height * scale};
            }
        }
        tiles[tokens[0][0]] = tile;
    }

    // Grid: every remaining non-empty line is a row
    int row = 0;
    size_t cols = 0;
    while (std::getline(loadedMap, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        cols = std::max(cols, line.size());

        for (size_t col = 0; col < line.size(); ++col) {
            auto it = tiles.find(line[col]);
            if (it == tiles.end()) continue;
            const MapTile& tile = it->second;
            ECSEngine::Point2D pos = {layout.origin.x + col * layout.tileWidth,
                                      layout.origin.y + row * layout.tileHeight};

            if (tile.description == "SPAWN_POINT") {
                info.playerSpawns.push_back({pos.x, pos.y + layout.tileHeight});
                continue;
            }
            if (tile.description == "ENEMY_SPAWN_POINT") {
                info.enemySpawns.push_back({pos.x, pos.y + layout.tileHeight});
                continue;
            }
            bool isExit = tile.description == "GOAL";
            bool isCheckpoint = tile.description == "CHECKPOINT";
            if (!tile.hasSprite && !tile.collision && !isExit) continue;  // air

            ECSEngine::EntityID id = em.CreateEntity("tile");
            em.AddComponent(id, ECSEngine::LocationComponent{pos});
            if (tile.hasSprite) {
                em.AddComponent(
                    id, ECSEngine::SpriteComponent{tile.sprite, tile.bounds, true, layout.layer});
            }

            if (tile.collision || tile.damage || tile.collectable || isExit || isCheckpoint) {
                ECSEngine::CollisionComponent c{};
                c.collisionBox = tile.box;
                c.previousCollisionBox = c.collisionBox;
                c.previousCollisionBox.topLeft += pos;
                c.doesDamage = tile.damage;
                c.exit = isExit;
                c.collectable = tile.collectable;
                c.heals = tile.collectable && tile.description == "HEAL";
                c.breakable = tile.breakable;
                c.checkpoint = isCheckpoint;
                // Collectables are dynamic so the collision system checks them against the
                // player, but they have no velocity or gravity so they stay put.
                c.staticEntity = !tile.collectable && !isExit;
                if (tile.collectable) {
                    em.AddComponent(id, ECSEngine::MovementComponent{{0, 0}});
                }
                em.AddComponent(id, c);
            }
        }
        ++row;
    }

    info.width = cols * layout.tileWidth;
    info.height = row * layout.tileHeight;
    return info;
}

// Written with help of Claude; prompts in README "AI Usage".
/**
 * Register frames laid out side by side in a sprite strip so they get consecutive SpriteIDs, as
 * the sprite system's animation expects. Each frame is the same size as the first, one frame width
 * to the right of the one before.
 * @param spriteM The sprite manager to register the frames with.
 * @param path Path to the strip image.
 * @param firstFrame Source rectangle of the first frame.
 * @param count Number of frames.
 * @return The first SpriteID and frame count.
 */
ECSEngine::Animation RegisterFrames(ECSEngine::SpriteManager& spriteM, const std::string& path,
                                    ECSEngine::Rect firstFrame, int count) {
    ECSEngine::Animation animation{spriteM.RegisterTexture(path, firstFrame), count};
    for (int i = 1; i < count; ++i) {
        ECSEngine::Rect frame = firstFrame;
        frame.topLeft.x += static_cast<float>(i) * firstFrame.width;
        (void)spriteM.RegisterTexture(path, frame);
    }
    return animation;
}

/**
 * Register every 128x128 frame of a horizontal sprite strip so the frames get consecutive
 * SpriteIDs, as the sprite system's animation expects.
 * @param spriteM The sprite manager to register the frames with.
 * @param path Path to the strip image.
 * @param count Number of frames in the strip.
 * @return The strip's first SpriteID and frame count.
 */
ECSEngine::Animation RegisterStrip(ECSEngine::SpriteManager& spriteM, const std::string& path,
                                   int count) {
    return RegisterFrames(spriteM, path, {{0, 0}, 128, 128}, count);
}

std::shared_ptr<Scene> MakeMenuScene(View& engine);
std::shared_ptr<Scene> MakeGameScene(View& engine);
std::shared_ptr<Scene> MakePauseScene(View& engine);
std::shared_ptr<Scene> MakeGameOverScene(View& engine);
std::shared_ptr<Scene> MakeWinScene(View& engine, const ECSEngine::tRunStats& stats);

// Written with help of Claude; prompts in README "AI Usage".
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
    sm.AddSystem(
        std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(gResourcePath + "DejaVuSans.ttf"));
    return scene;
}

/**
 * Add a still, animated screen-space sprite to a scene (used for the menu characters).
 * @param scene The scene to add it to.
 * @param animation The looping animation to play.
 * @param bounds Where to draw it on screen, in window pixels.
 * @param flipX Whether to mirror it (the art faces right).
 */
void AddMenuSprite(Scene& scene, ECSEngine::Animation animation, ECSEngine::Rect bounds,
                   bool flipX) {
    auto& em = scene.GetEntityManager();
    auto id = em.CreateEntity("menuSprite");
    em.AddComponent(id, ECSEngine::LocationComponent{bounds.topLeft});
    ECSEngine::SpriteComponent sprite{
        animation.first, {{0, 0}, bounds.width, bounds.height}, false};
    sprite.firstFrame = animation.first;
    sprite.frameCount = animation.count;
    sprite.frameDuration = 6;
    sprite.flipX = flipX;  // no MovementComponent, so the sprite system never changes it
    em.AddComponent(id, sprite);
}

std::shared_ptr<Scene> MakeMenuScene(View& engine) {
    auto scene =
        MakeTextScene(engine, {{"Wizard Game", 64}, {"Enter: start    Esc: quit", 28}},
                      {{ECSEngine::Key::Enter, [](View* e) { e->AddScene(MakeGameScene(*e)); }},
                       {ECSEngine::Key::Escape, [](View* e) { e->PopScene(); }}});

    // Idle wizard on the left and idle skeleton on the right, facing each other
    auto& spriteM = engine.GetSpriteManager();
    auto wizardIdle = RegisterStrip(spriteM, gResourcePath + "wizard/idle.png", 8);
    auto skeletonIdle = RegisterStrip(spriteM, gResourcePath + "skeleton/warrior/idle.png", 7);
    constexpr float kMenuSpriteSize = 240.f;
    AddMenuSprite(*scene, wizardIdle, {{30.f, 210.f}, kMenuSpriteSize, kMenuSpriteSize}, false);
    AddMenuSprite(*scene, skeletonIdle,
                  {{1024.f - 30.f - kMenuSpriteSize, 210.f}, kMenuSpriteSize, kMenuSpriteSize},
                  true);
    scene->GetSystemManager().AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());

    // Basic controls, below the characters
    const std::vector<std::string> controls = {
        "A / D: move",      "W / Space: jump",
        "Left Shift: dash", "Arrow keys: aim and cast (two keys for diagonals)",
        "Esc: pause",
    };
    float y = 480.f;
    AddText(*scene, "Controls", {300.f, y}, 26);
    y += 40.f;
    for (const std::string& line : controls) {
        AddText(*scene, line, {300.f, y}, 20);
        y += 30.f;
    }
    return scene;
}

std::shared_ptr<Scene> MakePauseScene(View& engine) {
    auto scene = MakeTextScene(
        engine, {{"Paused", 64}, {"Esc: resume    Q: main menu", 28}},
        {{ECSEngine::Key::Escape, [](View* e) { e->PopScene(); }}, {ECSEngine::Key::Q, [](View* e) {
                                                                        e->PopScene();
                                                                        e->PopScene();
                                                                    }}});
    scene->SetMode(ECSEngine::kSceneOverlayPause);
    return scene;
}

std::shared_ptr<Scene> MakeGameOverScene(View& engine) {
    return MakeTextScene(engine, {{"Game Over", 64}, {"Enter: retry    Esc: main menu", 28}},
                         {{ECSEngine::Key::Enter,
                           [](View* e) {
                               e->PopScene();
                               e->PopScene();
                               e->AddScene(MakeGameScene(*e));
                           }},
                          {ECSEngine::Key::Escape, [](View* e) {
                               e->PopScene();
                               e->PopScene();
                           }}});
}

// Written with help of Claude Code (Claude Opus 5.5).
// Prompt: "For the end screen, show total time taken and score". Covers FormatTime and the
// stats lines in MakeWinScene.
/**
 * Format a frame count as minutes and seconds, for example "1:05.3".
 * @param frames Frames at the engine's 60 frames per second.
 * @return The formatted time.
 */
std::string FormatTime(int frames) {
    int tenths = frames / 6;  // 60 frames per second
    int minutes = tenths / 600;
    int seconds = (tenths / 10) % 60;
    std::string secs = std::to_string(seconds);
    if (secs.size() < 2) secs = "0" + secs;
    return std::to_string(minutes) + ":" + secs + "." + std::to_string(tenths % 10);
}

std::shared_ptr<Scene> MakeWinScene(View& engine, const ECSEngine::tRunStats& stats) {
    return MakeTextScene(engine,
                         {{"You Win!", 64},
                          {"Time: " + FormatTime(stats.frames), 32},
                          {"Score: " + std::to_string(stats.score), 32},
                          {"Enter: main menu", 28}},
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

    // Damage flash shader, used by the health system on hurt sprites
    auto& shaderM = gameScene->GetShaderManager();
    shaderM.RegisterShader(gResourcePath + "shaders/damaged.frag", "damaged");
    if (sf::Shader* damaged = shaderM.GetShader("damaged")) {
        damaged->setUniform("texture", sf::Shader::CurrentTexture);
    }

    // Load maps: two parallax background layers behind the terrain. Each background cell is one
    // full-screen image, so it is scaled to the window height.
    const std::string levelDir = gResourcePath + "maps/level_1/";
    const std::string imageDir = gResourcePath + "level/";
    MapLayout farLayout{{0, 0}, 1366.f, 768.f, 1334.f, 32};
    MapLayout nearLayout{{0, 0}, 1366.f, 768.f, 1334.f, 96};
    LoadMap(engine, *gameScene, levelDir + "decor1.map", imageDir, farLayout);
    LoadMap(engine, *gameScene, levelDir + "decor2.map", imageDir, nearLayout);
    MapInfo terrain = LoadMap(engine, *gameScene, levelDir + "terrain.map", imageDir);

    // Place player on the map's spawn point, feet on the bottom of the cell
    constexpr float kPlayerSize = 160.f;
    constexpr int kAnimationFrameDuration = 6;  // engine frames per animation frame
    ECSEngine::Point2D playerSpawn({832, 512});
    if (!terrain.playerSpawns.empty()) {
        playerSpawn = terrain.playerSpawns.front();
        playerSpawn.y -= kPlayerSize;
    }

    ECSEngine::Animation wizardIdle = RegisterStrip(spriteM, gResourcePath + "wizard/idle.png", 8);
    ECSEngine::Animation wizardRun = RegisterStrip(spriteM, gResourcePath + "wizard/run.png", 8);
    ECSEngine::Animation wizardJump = RegisterStrip(spriteM, gResourcePath + "wizard/jump.png", 8);

    auto playerId = em.CreateEntity("player");
    em.AddComponent(playerId, ECSEngine::LocationComponent{playerSpawn});
    em.AddComponent(playerId, ECSEngine::MovementComponent{{0, 0}});
    em.AddComponent(playerId, ECSEngine::GravityComponent{{0.f, 0.5f}, 0});

    ECSEngine::CollisionComponent playerC{};
    playerC.staticEntity = 0;
    playerC.collisionBox = {{45, 80}, 45, 80};
    playerC.previousCollisionBox = playerC.collisionBox;
    playerC.previousCollisionBox.topLeft += playerSpawn;
    em.AddComponent(playerId, playerC);

    ECSEngine::SpriteComponent playerSprite{
        wizardIdle.first, {{0, 0}, kPlayerSize, kPlayerSize}, true};
    playerSprite.firstFrame = wizardIdle.first;
    playerSprite.frameCount = wizardIdle.count;
    playerSprite.frameDuration = kAnimationFrameDuration;
    em.AddComponent(playerId, playerSprite);
    em.AddComponent(playerId,
                    ECSEngine::AnimationSetComponent{playerId, wizardIdle, wizardRun, wizardJump});
    em.AddComponent(playerId, ECSEngine::InputComponent(playerId));
    ECSEngine::ShooterComponent shooter{};
    shooter.entityId = playerId;
    em.AddComponent(playerId, shooter);
    em.AddComponent(playerId, ECSEngine::RespawnComponent{playerSpawn});

    // Enemies on the map's enemy spawn points, feet on the bottom of the cell
    constexpr float kEnemySize = 160.f;
    ECSEngine::Animation skeletonWalk =
        RegisterStrip(spriteM, gResourcePath + "skeleton/warrior/walk.png", 7);
    for (ECSEngine::Point2D enemySpawn : terrain.enemySpawns) {
        enemySpawn.y -= kEnemySize;
        auto enemyId = em.CreateEntity("skeleton");
        em.AddComponent(enemyId, ECSEngine::LocationComponent{enemySpawn});
        em.AddComponent(enemyId, ECSEngine::MovementComponent{{0, 0}});
        em.AddComponent(enemyId, ECSEngine::GravityComponent{{0.f, 0.5f}, 0});

        ECSEngine::CollisionComponent enemyC{};
        enemyC.collisionBox = {{60, 80}, 55, 80};
        enemyC.previousCollisionBox = enemyC.collisionBox;
        enemyC.previousCollisionBox.topLeft += enemySpawn;
        em.AddComponent(enemyId, enemyC);

        ECSEngine::SpriteComponent enemySprite{
            skeletonWalk.first, {{0, 0}, kEnemySize, kEnemySize}, true};
        enemySprite.firstFrame = skeletonWalk.first;
        enemySprite.frameCount = skeletonWalk.count;
        enemySprite.frameDuration = kAnimationFrameDuration;
        em.AddComponent(enemyId, enemySprite);
        em.AddComponent(enemyId, ECSEngine::HealthComponent{enemyId, 3, 3});

        ECSEngine::EnemyComponent enemy{};
        enemy.entityId = enemyId;
        enemy.detectRange = 400.f;
        enemy.speed = 3.f;
        enemy.contactDamage = 1;
        em.AddComponent(enemyId, enemy);
    }

    const int playerMaxHealth = 3;
    em.AddComponent(playerId,
                    ECSEngine::HealthComponent{playerId, playerMaxHealth, playerMaxHealth});

    // Place health ui
    auto heartSprite =
        spriteM.RegisterTexture(gResourcePath + "level/collectables/life.png", {{0, 0}, 128, 128});

    for (int i = 0; i < playerMaxHealth; ++i) {
        auto heartId = em.CreateEntity("heart" + std::to_string(i));
        em.AddComponent(heartId, ECSEngine::HeartComponent{heartId, i});
        em.AddComponent(heartId,
                        ECSEngine::SpriteComponent{heartSprite, {{0, 0}, 48, 48}, false, 200});
        em.AddComponent(heartId,
                        ECSEngine::LocationComponent{{20.f + static_cast<float>(i) * 50.f, 20.f}});
    }

    // Projectile animations: the flight frames of the wizard's charge effects, cropped to 64x32
    ECSEngine::Animation boltAnimation =
        RegisterFrames(spriteM, gResourcePath + "wizard/charge_2.png", {{128, 48}, 64, 32}, 4);
    ECSEngine::Animation heavyAnimation =
        RegisterFrames(spriteM, gResourcePath + "wizard/charge_1.png", {{64, 48}, 64, 32}, 4);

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
    em.AddComponent(camera, ECSEngine::CameraComponent{
                                {playerSpawn.x, terrain.height > 0 ? terrain.height / 2 : 448.f},
                                1.f,
                                {{358.4f, 0.f}, 307.2f, 768.f},
                                {{460.8f, 0.f}, 102.4f, 768.f},
                                0.05f});

    // Written with help of Claude; prompts in README "AI Usage".
    // Particles: one emitter that any system can queue bursts on, and a small blue spark sprite
    auto emitterId = em.CreateEntity("particleEmitter");
    em.AddComponent(emitterId, ECSEngine::ParticleEmitterComponent{});
    auto particleSprite =
        spriteM.RegisterTexture(gResourcePath + "wizard/charge_2.png", {{36, 58}, 9, 9});

    // Written with help of Claude; prompts in README "AI Usage".
    // Charge aura around the player, drawn by the aura shader. Its sprite is only there to give
    // the quad a spot in the sprite sheet; the shader draws the glow itself.
    gameScene->GetShaderManager().RegisterShader(gResourcePath + "shaders/aura.frag", "aura");
    auto auraId = em.CreateEntity("aura");
    em.AddComponent(auraId, ECSEngine::LocationComponent{playerSpawn});
    ECSEngine::SpriteComponent auraSprite{particleSprite, {{0, 0}, 0, 0}, true};
    auraSprite.shader = "aura";
    em.AddComponent(auraId, auraSprite);
    em.AddComponent(auraId, ECSEngine::AuraComponent{auraId, playerId, 150.f, 190.f});

    // Spinning coin dropped by broken crates: coin_01.png to coin_06.png, registered one after
    // another so the frames get consecutive SpriteIDs
    ECSEngine::Animation coinAnimation{0, 6};
    for (int i = 1; i <= coinAnimation.count; ++i) {
        auto frame = spriteM.RegisterTexture(gResourcePath + "level/collectables/coin_0" +
                                             std::to_string(i) + ".png");
        if (i == 1) coinAnimation.first = frame;
    }

    // Add all systems
    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(
        std::make_unique<ECSEngine::ShootSystem<COMPONENTS>>(boltAnimation, heavyAnimation));
    sm.AddSystem(std::make_unique<ECSEngine::ProjectileSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::EnemyAISystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::FlockSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::BreakableSystem<COMPONENTS>>(coinAnimation));
    sm.AddSystem(std::make_unique<ECSEngine::ParticleSystem<COMPONENTS>>(particleSprite));
    sm.AddSystem(std::make_unique<ECSEngine::AuraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::AnimationStateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::HealthSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GameStateSystem<COMPONENTS>>(
        [](View* e) { e->AddScene(MakePauseScene(*e)); },
        [](View* e, const ECSEngine::tRunStats&) { e->AddScene(MakeGameOverScene(*e)); },
        [](View* e, const ECSEngine::tRunStats& stats) { e->AddScene(MakeWinScene(*e, stats)); }));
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
    soundM.RegisterSound(gResourcePath + "new_sfx/jumpswoosh.ogg", "playerJump", 50.f);
    soundM.RegisterSound(gResourcePath + "sfx_gem.ogg", "starCollect", 30.f);
    soundM.RegisterSound(gResourcePath + "footstep_grass_003.ogg", "playerLand", 50.f);
    soundM.RegisterSound(gResourcePath + "footstep_snow_001.ogg", "wallSlide", 50.f);
    soundM.RegisterSound(gResourcePath + "new_sfx/grunt.ogg", "playerHurt", 50.f);
    soundM.RegisterSound(gResourcePath + "new_sfx/shimmer_1.ogg", "playerShoot", 25.f);
    soundM.RegisterSound(gResourcePath + "new_sfx/skeleton.ogg", "enemyHit", 90.f);

    engine.AddScene(MakeMenuScene(engine));
    engine.Run();
    return 0;
}
