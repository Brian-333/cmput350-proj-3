#include <cassert>
#include <functional>
#include <vector>

#include "Component.h"
#include "ECSEngine.h"
#include "EntityManager.h"
#include "SoundManager.h"
#include "SpriteManager.h"

/**
 * Test adding, getting, and removing components and entities in the entity manager.
 */
void TestEntityManager() {
    ECSEngine::EntityManager<int, float, char> entityManager;
    ECSEngine::EntityID entity = entityManager.CreateEntity("entity1");
    ECSEngine::ComponentStorage<float>& floatComponentStorage =
        entityManager.GetComponentStorage<float>();

    // Check that the float component storage is empty
    assert(floatComponentStorage.size() == 0);

    // Add a component to the entity
    entityManager.AddComponent(entity, 1);

    // Check that the component was added
    assert(entityManager.HasComponent<int>(entity));
    assert(entityManager.GetComponent<int>(entity) == 1);

    // Add a float component to the entity
    entityManager.AddComponent(entity, 2.0f);

    // Check that the components were added
    assert(entityManager.HasComponent<int>(entity));
    assert(entityManager.HasComponent<float>(entity));
    assert(!entityManager.HasComponent<char>(entity));

    // Remove the int component
    entityManager.RemoveComponent<int>(entity);

    // Check that the component was removed
    assert(!entityManager.HasComponent<int>(entity));

    // Check that the float component was not removed
    assert(entityManager.HasComponent<float>(entity));
    assert(entityManager.GetComponent<float>(entity) == 2.0f);
    assert(floatComponentStorage.size() == 1);
    assert(floatComponentStorage[0] == 2.0f);

    // Remove the float component
    entityManager.RemoveComponent<float>(entity);

    // Check that the component was removed
    assert(!entityManager.HasComponent<float>(entity));
    assert(floatComponentStorage.size() == 0);

    // Remove the entity
    entityManager.AddComponent(entity, 3);
    entityManager.AddComponent(entity, 4.0f);
    entityManager.AddComponent(entity, 'c');
    entityManager.RemoveEntity(entity);

    // Check that the entity was removed
    assert(entityManager.GetComponentStorage<int>().size() == 0);
    assert(entityManager.GetComponentStorage<float>().size() == 0);
    assert(entityManager.GetComponentStorage<char>().size() == 0);

    std::cout << "EntityManager test passed" << std::endl;
}

/**
 * Test registering and playing a sound, and re-registering it with a new volume.
 */
void TestSoundManager() {
    ECSEngine::SoundManager soundManager;
    soundManager.RegisterSound("../assets/sfx_gem.ogg", "gem");
    sf::Sound& currentSound = soundManager.GetSound("gem");
    currentSound.play();
    while (currentSound.getStatus() == sf::Sound::Status::Playing) {
        sf::sleep(sf::milliseconds(10));
    }
    assert(currentSound.getVolume() == 100);

    soundManager.RegisterSound("../assets/sfx_gem.ogg", "gem", 50);
    currentSound = soundManager.GetSound("gem");
    currentSound.play();
    while (currentSound.getStatus() == sf::Sound::Status::Playing) {
        sf::sleep(sf::milliseconds(10));
    }
    assert(currentSound.getVolume() == 50);
    std::cout << "SoundManager test passed" << std::endl;
}

// This test is written with help of Cursor AI.
/**
 * Test that registered sprites get separate IDs, are packed into one shared sprite sheet with
 * their pixels intact, and that registering the same sprite twice reuses its ID.
 */
void TestSpriteManager() {
    const std::string path = "../assets/spritesheet-tiles-default.png";
    ECSEngine::SpriteManager spriteManager;
    ECSEngine::Rect rect{{0, 0}, 16, 16};
    ECSEngine::SpriteID id0 = spriteManager.RegisterTexture(path, rect);
    ECSEngine::SpriteID id1 = spriteManager.RegisterTexture(path, {{16, 0}, 16, 16});
    assert(id0 == 0);
    assert(id1 == 1);
    assert(spriteManager.RegisterTexture(path, rect) == id0);
    assert(&spriteManager.GetSprite(id0) != &spriteManager.GetSprite(id1));

    const sf::Sprite& sprite1 = spriteManager.GetSprite(id1);
    assert(spriteManager.GetSprite(id0).getTextureRect().size.x == 16);
    assert(&sprite1.getTexture() == &spriteManager.GetTexture());
    assert(spriteManager.GetSprite(id0).getTextureRect() != sprite1.getTextureRect());

    sf::Image source(path);
    sf::Image sheet = spriteManager.GetTexture().copyToImage();
    sf::Vector2u dest(sprite1.getTextureRect().position);
    for (unsigned y = 0; y < 16; ++y) {
        for (unsigned x = 0; x < 16; ++x) {
            assert(sheet.getPixel({dest.x + x, dest.y + y}) == source.getPixel({16 + x, y}));
        }
    }
    std::cout << "SpriteManager test passed" << std::endl;
}

// This test is written with help of Cursor AI.
// Prompt: Write a test for generating packed sheet for wizard
/**
 * Test packing every wizard animation frame into the sprite sheet: each animation's frames get
 * consecutive SpriteIDs (as SpriteComponent animations expect), frames do not overlap, every
 * frame's pixels match its source strip, and re-registering a frame reuses its ID. The packed
 * sheet is saved to wizard_sheet.png in the working directory for visual inspection.
 */
void TestWizardSpriteSheet() {
    struct Animation {
        std::string file;
        unsigned frameWidth;
    };
    // Every strip is one row of frames, 128 px tall; the charge effects use narrower frames.
    const std::vector<Animation> animations = {
        {"attack_1.png", 128}, {"attack_2.png", 128},    {"charge_1.png", 64},
        {"charge_2.png", 64},  {"dead.png", 128},        {"hurt.png", 128},
        {"idle.png", 128},     {"jump.png", 128},        {"magic_arrow.png", 128},
        {"magic_sphere.png", 128}, {"run.png", 128},     {"walk.png", 128},
    };
    const std::string dir = "../assets/wizard/";

    ECSEngine::SpriteManager spriteManager;
    std::vector<sf::IntRect> sheetRects;
    for (const Animation& animation : animations) {
        sf::Image source(dir + animation.file);
        assert(source.getSize().x % animation.frameWidth == 0);
        unsigned frameCount = source.getSize().x / animation.frameWidth;
        float frameHeight = static_cast<float>(source.getSize().y);

        ECSEngine::SpriteID firstFrame = 0;
        for (unsigned frame = 0; frame < frameCount; ++frame) {
            ECSEngine::Rect rect{{static_cast<float>(frame * animation.frameWidth), 0.f},
                                 static_cast<float>(animation.frameWidth), frameHeight};
            ECSEngine::SpriteID id = spriteManager.RegisterTexture(dir + animation.file, rect);
            if (frame == 0) firstFrame = id;
            assert(id == firstFrame + frame);
            assert(id == sheetRects.size());
            sheetRects.push_back(spriteManager.GetSprite(id).getTextureRect());
        }
        ECSEngine::Rect firstRect{{0, 0}, static_cast<float>(animation.frameWidth), frameHeight};
        assert(spriteManager.RegisterTexture(dir + animation.file, firstRect) == firstFrame);
    }
    assert(sheetRects.size() == 92);

    sf::Image sheet = spriteManager.GetTexture().copyToImage();
    sf::IntRect sheetBounds({0, 0}, sf::Vector2i(sheet.getSize()));
    for (std::size_t i = 0; i < sheetRects.size(); ++i) {
        assert(sheetBounds.findIntersection(sheetRects[i]) == sheetRects[i]);
        for (std::size_t j = i + 1; j < sheetRects.size(); ++j) {
            assert(!sheetRects[i].findIntersection(sheetRects[j]));
        }
    }

    ECSEngine::SpriteID id = 0;
    for (const Animation& animation : animations) {
        sf::Image source(dir + animation.file);
        unsigned frameCount = source.getSize().x / animation.frameWidth;
        for (unsigned frame = 0; frame < frameCount; ++frame, ++id) {
            sf::Vector2u dest(sheetRects[id].position);
            sf::Vector2u size(sheetRects[id].size);
            assert(size.x == animation.frameWidth && size.y == source.getSize().y);
            for (unsigned y = 0; y < size.y; ++y) {
                for (unsigned x = 0; x < size.x; ++x) {
                    assert(sheet.getPixel({dest.x + x, dest.y + y}) ==
                           source.getPixel({frame * animation.frameWidth + x, y}));
                }
            }
        }
    }

    bool saved = sheet.saveToFile("wizard_sheet.png");
    assert(saved);
    (void)saved;
    std::cout << "Wizard sprite sheet test passed (" << sheet.getSize().x << "x"
              << sheet.getSize().y << ", saved to wizard_sheet.png)" << std::endl;
}

#define TEST_COMPONENTS \
    ECSEngine::LocationComponent, ECSEngine::CollisionComponent, ECSEngine::InputComponent
using TestEngineView = ECSEngine::EngineView<TEST_COMPONENTS>;
using TestSceneView = ECSEngine::SceneView<TEST_COMPONENTS>;

/**
 * A system that runs a callback, used to script scene changes in tests.
 */
class CallbackSystem : public ECSEngine::System<TEST_COMPONENTS> {
public:
    using Callback = std::function<ECSEngine::tSystemReturn(TestEngineView*, TestSceneView*)>;

    /**
     * @param callback Called every time the system runs.
     * @param isDrawSystem Whether the system still runs while its scene is paused.
     */
    CallbackSystem(Callback callback, bool isDrawSystem)
        : mCallback(std::move(callback)), mIsDrawSystem(isDrawSystem) {}

    ECSEngine::tSystemReturn Run(TestEngineView* engine, TestSceneView* scene) override {
        return mCallback(engine, scene);
    }
    const std::string& GetName() const override {
        static std::string name("CallbackSystem");
        return name;
    }
    bool IsDrawSystem() const override { return mIsDrawSystem; }

private:
    Callback mCallback;
    bool mIsDrawSystem;
};

// This test is written with help of Cursor AI.
/**
 * Test that a kSceneOverlayPause scene freezes the scene below while still drawing it, that a
 * kSceneOverlayRun scene lets the scene below keep running, and that scenes finishing in the
 * same frame are each removed once.
 */
void TestSceneOverlays() {
    ECSEngine::ECSEngine<TEST_COMPONENTS> engine(320, 240, "Scene overlay test");
    int gameRuns = 0, gameDraws = 0, pauseRuns = 0, inventoryRuns = 0;

    auto pause = engine.MakeScene();
    pause->SetMode(ECSEngine::kSceneOverlayPause);
    pause->GetSystemManager().AddSystem(std::make_unique<CallbackSystem>(
        [&](TestEngineView*, TestSceneView*) {
            return ++pauseRuns == 3 ? ECSEngine::kExit : ECSEngine::kContinue;
        },
        false));

    auto inventory = engine.MakeScene();
    inventory->SetMode(ECSEngine::kSceneOverlayRun);
    inventory->GetSystemManager().AddSystem(std::make_unique<CallbackSystem>(
        [&](TestEngineView*, TestSceneView*) {
            return ++inventoryRuns == 2 ? ECSEngine::kExit : ECSEngine::kContinue;
        },
        false));

    auto game = engine.MakeScene();
    game->GetSystemManager().AddSystem(std::make_unique<CallbackSystem>(
        [&](TestEngineView* view, TestSceneView*) {
            ++gameRuns;
            if (gameRuns == 1) view->AddScene(pause);
            if (gameRuns == 2) view->AddScene(inventory);
            return gameRuns == 4 ? ECSEngine::kExit : ECSEngine::kContinue;
        },
        false));
    game->GetSystemManager().AddSystem(std::make_unique<CallbackSystem>(
        [&](TestEngineView*, TestSceneView*) {
            ++gameDraws;
            return ECSEngine::kContinue;
        },
        true));

    // Frame 1: game alone. Frames 2-4: paused under the pause menu, which ends on frame 4.
    // Frame 5: game alone. Frames 6-7: running under the inventory; both end on frame 7, where
    // the game's draw system is skipped because its update system exits first.
    engine.AddScene(game);
    engine.Run();
    assert(gameRuns == 4);
    assert(gameDraws == 6);
    assert(pauseRuns == 3);
    assert(inventoryRuns == 2);
    assert(engine.GetScene() == nullptr);
    std::cout << "Scene overlay test passed" << std::endl;
}

/**
 * Run all engine tests.
 * @param argc The number of command line arguments (unused).
 * @param argv The command line arguments (unused).
 * @return 0 if every test passes.
 */
int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    TestEntityManager();
    TestSoundManager();
    TestSpriteManager();
    TestWizardSpriteSheet();
    TestSceneOverlays();
    return 0;
}