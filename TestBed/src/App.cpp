#include "App.h"

#include <iostream>
#include <algorithm>
#include <array>
#include <cmath>
#include <sstream>
#include <thread>

#include <tracy/Tracy.hpp>
// #include <bits/this_thread_sleep.h>

App::App()
{
    m_window = std::make_unique<womp::Window>(WIDTH, HEIGHT, "Womp Womp");

    m_wompRenderer = std::make_unique<womp::WompRenderer>(*m_window);
}

App::~App()
{
    m_wompRenderer.reset();
    m_window.reset();
}

void App::run()
{
    m_textureHandle = m_wompRenderer->createTexture("../resources/kobeSilly.png");
    m_font = m_wompRenderer->createFont("../resources/SpaceNova-6Rpd1.otf", 24);

    m_catHandle = m_wompRenderer->createTexture("../resources/cat.png");

    const auto black = 0xFF000000;
    const auto magenta = 0xFFFF00FF;

    std::array<std::uint32_t, 4> pixels{black, magenta, magenta, black};
    m_errorHandle = m_wompRenderer->createTexture(glm::vec2{2, 2}, pixels.data());
    double counter = 0;
    int testCounter = 0;

    double fpsTimer = 0.0;
    int frameCount = 0;

    double time = 0.0;

    while (!m_window->shouldClose())
    {
        ZoneScopedN("App frame");
        vov::DeltaTime::GetInstance().Update();
        m_window->pollEvents();

        auto pos = m_window->getMousePosition();


        counter += vov::DeltaTime::GetInstance().GetDeltaTime() * 10;
        time += vov::DeltaTime::GetInstance().GetDeltaTime();
        testCounter += 1;

        const std::string counterText = "Counter: " + std::to_string(testCounter);
        m_wompRenderer->drawText(m_font, counterText, glm::vec2{static_cast<float>(cos(counter)), 400});
        m_wompRenderer->drawText(m_font, "drawText, tinted", glm::vec2{20, 450}, glm::vec4{1.0f, 0.8f, 0.2f, 1.0f});

        m_wompRenderer->drawTexture(m_textureHandle, WP_Rect{0, 0, 128, 128}, WP_Rect{0, 0, 128, 128});

        m_wompRenderer->drawTexture(m_errorHandle, WP_Rect{0, 0, 2, 2}, WP_Rect{200, 200, 100, 100});

        m_wompRenderer->drawText(m_font, std::string("Mouse is at: ") + std::to_string(pos.x) + ":" + std::to_string(pos.y), glm::vec2{pos.x, pos.y});

        m_wompRenderer->render();

        frameCount++;
        fpsTimer += vov::DeltaTime::GetInstance().GetDeltaTime();
        if (fpsTimer >= 1.0)
        {
            std::cout << "FPS: " << frameCount << std::endl;
            frameCount = 0;
            fpsTimer = 0.0;
        }

        {
            ZoneScopedN("Frame cap sleep");
            std::this_thread::sleep_for(vov::DeltaTime::GetInstance().SleepDuration());
        }
    }
    m_wompRenderer->waitIdle();
}
