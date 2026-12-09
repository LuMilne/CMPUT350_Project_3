#pragma once

#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include <SFML/Graphics.hpp>

#include "EntityManager.h"
#include "ShaderManager.h"
#include "SoundManager.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include "Scene.h"

namespace ECSEngine {

template <typename... Components>
class StartSystem : public System<Components...> {
public:
    explicit StartSystem(
        const std::string& fontPath,
        std::string prompt =    "You have 30 seconds to collect 5 crystals.\n"
                                "Collecting a crystal buys you 5 seconds.\n"
                                "Press any key to start.\n"
                                "Press q to exit.")
        : mMessage(std::move(prompt)) {
        // Load menu font
        if (!mFont.openFromFile(fontPath + "Kenney Future Narrow.ttf")) {
            throw std::runtime_error("StartSystem: failed to load font: " + fontPath);
        }
        // Set start menu text to prompt user
        mPrompt.emplace(mFont, mMessage, 36);
        mPrompt->setFillColor(sf::Color::White);
        const auto bounds = mPrompt->getLocalBounds();
        mPrompt->setOrigin({
            bounds.position.x + bounds.size.x / 2.f,
            bounds.position.y + bounds.size.y / 2.f
        });
    }

    // Inherited but unused
    const std::string& GetName() const override {
        static const std::string name("StartSystem");
        return name;
    }

    tSystemReturn Run([[maybe_unused]] EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto window = scene->GetWindowManager().GetWindow();
        while (const auto event = window->pollEvent()) {    // Handle input events that change game state
            if (event->is<sf::Event::Closed>()) {   // Manuallly close window
                window->close();
                return kContinue;
            }
            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                return HandleKeyInputs(keyPressed, window);
            }
        }

        // Draw window
        window->clear(sf::Color{255, 165, 0});
        const auto size = window->getSize();
        mPrompt->setPosition({
            float(size.x) / 2.f,
            float(size.y) / 2.f
        });
        window->draw(*mPrompt);
        return kContinue;
    }

protected:
    virtual tSystemReturn HandleKeyInputs(
        const sf::Event::KeyPressed* keyPressed,
        std::shared_ptr<sf::RenderWindow> window) {
        if (keyPressed->code == sf::Keyboard::Key::Q) { // Q = Quit game
            window->close();
            return kContinue;
        }
        return kExit;   // Anything else = Run game
    }

private:
    sf::Font mFont;
    std::optional<sf::Text> mPrompt;
    std::string mMessage;
};

template <typename... Components>
class MenuSystem : public StartSystem<Components...> {
public:
    explicit MenuSystem(const std::string& fontPath)
        : StartSystem<Components...>(
            fontPath,
            "press Esc to resume\npress q to exit\npress r to restart") {}

private:
    tSystemReturn HandleKeyInputs(
        const sf::Event::KeyPressed* keyPressed,
        std::shared_ptr<sf::RenderWindow> window) override {
        if (keyPressed->code == sf::Keyboard::Key::Q) { // Q = Quit game
            window->close();
            return kContinue;
        }
        else if (keyPressed->code == sf::Keyboard::Key::R) { // R = Restart game
            return kRestart;
        }
        else if (keyPressed->code == sf::Keyboard::Key::Escape) { // Esc = Resume game
            return kExit;
        }
        return kExit;   // Anything else = Run game
    }
};

}  // namespace ECSEngine
