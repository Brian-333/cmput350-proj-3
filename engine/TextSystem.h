#pragma once

#include <iostream>
#include <string>

#include "ECSEngine.h"
#include "TextComponent.h"
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Text.hpp>

namespace ECSEngine {

/**
 * Draws every entity's TextComponent in screen space.
 */
template <typename... Components>
class TextSystem : public System<Components...> {
public:
    /**
     * Create the text system and load its font.
     * @param fontPath Path to a .ttf font file.
     */
    explicit TextSystem(const std::string& fontPath) {
        if (!mFont.openFromFile(fontPath)) {
            std::cerr << "Failed to load font: " << fontPath << "\n";
        }
    }

    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    const std::string& GetName() const override {
        static std::string name("TextSystem");
        return name;
    }

    /**
     * This system only draws, so it keeps running while its scene is paused.
     * @return True.
     */
    bool IsDrawSystem() const override { return true; }

    /**
     * Draw each TextComponent in the scene.
     * @param scene The scene view used to access the entity and window managers.
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        auto window = scene->GetWindowManager().GetWindow();
        auto& texts = em.template GetComponentStorage<TextComponent>();

        for (std::size_t i = 0; i < texts.mStorage.size(); ++i) {
            if (texts.valid(i) == false) {
                continue;
            }

            auto& text = texts[i];

            sf::Text label(mFont, text.text, text.size);
            label.setPosition({text.position.x, text.position.y});
            window->draw(label);
        }

        return kContinue;
    }

private:
    sf::Font mFont;
};

}  // namespace ECSEngine
