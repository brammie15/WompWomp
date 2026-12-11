#include "TestBed.h"

#include <array>
#include <cmath>
#include <iostream>
#include <string>
#include <thread>

#include <tracy/Tracy.hpp>

#include "DeltaTime.h"
#include "Apps/InputApp.h"
#include "Apps/ParticlesApp.h"
#include "Apps/RectsApp.h"
#include "Apps/SpritesApp.h"
#include "Apps/TextApp.h"

namespace {
    struct AppEntry {
        const char* name;
        std::unique_ptr<App> (*create)(const AppContext&);
    };

    template <typename T>
    std::unique_ptr<App> makeApp(const AppContext& context) {
        return std::make_unique<T>(context);
    }

    constexpr std::array Apps{
        AppEntry{"Sprites", makeApp<SpritesApp>},
        AppEntry{"Rects", makeApp<RectsApp>},
        AppEntry{"Text", makeApp<TextApp>},
        AppEntry{"Input", makeApp<InputApp>},
        AppEntry{"Particles", makeApp<ParticlesApp>},
    };
    static_assert(Apps.size() <= 12, "Every app gets its own F key");
}

TestBed::TestBed() {
    m_window = std::make_unique<womp::Window>(WIDTH, HEIGHT, "Womp Womp");
    m_renderer = std::make_unique<womp::WompRenderer>(*m_window);

    m_font = m_renderer->createFont("../resources/SpaceNova-6Rpd1.otf", 24);
    m_bigFont = m_renderer->createFont("../resources/SpaceNova-6Rpd1.otf", 64);
}

void TestBed::run() {
    switchTo(0);

    while (!m_window->shouldClose()) {
        ZoneScopedN("App frame");
        auto& deltaTime = vov::DeltaTime::GetInstance();
        deltaTime.Update();
        m_window->pollEvents();

        handleShortcuts();

        m_app->update(static_cast<float>(deltaTime.GetDeltaTime()));
        m_app->draw();
        drawOverlay();
        m_renderer->render();

        updateFps(deltaTime.GetDeltaTime());

        if (m_frameCapEnabled) {
            ZoneScopedN("Frame cap sleep");
            std::this_thread::sleep_for(deltaTime.SleepDuration());
        }
    }
    m_renderer->waitIdle();
}

void TestBed::switchTo(size_t index) {
    m_app.reset();
    m_app = Apps[index].create({*m_window, *m_renderer, m_font, m_bigFont});
    m_appIndex = index;

    vov::DeltaTime::GetInstance().Update();
}

void TestBed::handleShortcuts() {
    const womp::Input& input = m_window->getInput();

    if (!m_app->wantsTextInput()) {
        if (input.isKeyPressed(womp::Key::V)) {
            m_renderer->setVSync(!m_renderer->isVSync());
        }
        if (input.isKeyPressed(womp::Key::L)) {
            m_frameCapEnabled = !m_frameCapEnabled;
        }
    }

    if (input.isKeyPressed(womp::Key::Tab)) {
        const bool backwards = input.isKeyDown(womp::Key::LeftShift) || input.isKeyDown(womp::Key::RightShift);
        switchTo((m_appIndex + (backwards ? Apps.size() - 1 : 1)) % Apps.size());
        return;
    }
    for (size_t i{0}; i < Apps.size(); ++i) {
        const auto key = static_cast<womp::Key>(static_cast<int>(womp::Key::F1) + static_cast<int>(i));
        if (input.isKeyPressed(key) && i != m_appIndex) {
            switchTo(i);
            return;
        }
    }
}

void TestBed::drawOverlay() const {
    constexpr float barHeight = 80.0f;
    const glm::vec2 size = m_window->getSize();
    m_renderer->drawRect(WP_Rect{0, size.y - barHeight, size.x, barHeight}, glm::vec4{0.0f, 0.0f, 0.0f, 0.8f});

    const std::string count = std::to_string(Apps.size());
    const std::string title = std::to_string(m_appIndex + 1) + "/" + count + " " + Apps[m_appIndex].name;
    m_renderer->drawText(m_font, title, glm::vec2{20, size.y - 34});

    const bool shortcuts = !m_app->wantsTextInput();
    const std::string status = std::string("VSync: ") + (m_renderer->isVSync() ? "on" : "off") +
                               (shortcuts ? " (V)" : "") +
                               "   Frame cap: " + (m_frameCapEnabled ? "on" : "off") +
                               (shortcuts ? " (L)" : "") +
                               "   FPS: " + std::to_string(m_lastFps);
    m_renderer->drawText(m_font, status, glm::vec2{20, size.y - 66}, glm::vec4{0.6f, 0.8f, 1.0f, 1.0f});
}

void TestBed::updateFps(double dt) {
    constexpr double FpsUpdateInterval = 0.25;

    m_frameCount++;
    m_fpsTimer += dt;
    if (m_fpsTimer >= FpsUpdateInterval) {
        m_lastFps = static_cast<int>(std::lround(m_frameCount / m_fpsTimer));
        m_frameCount = 0;
        m_fpsTimer = 0.0;
    }

    m_consoleTimer += dt;
    if (m_consoleTimer >= 1.0) {
        std::cout << "FPS: " << m_lastFps << std::endl;
        m_consoleTimer = 0.0;
    }
}
