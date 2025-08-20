#include "App.h"

#include <iostream>
#include <bits/this_thread_sleep.h>

App::App() {
    m_window = std::make_unique<womp::Window>(WIDTH, HEIGHT, "Womp Womp");

    m_wompRenderer = std::make_unique<womp::WompRenderer>(*m_window);
}

App::~App() {
    m_wompRenderer.reset();
    m_window.reset();
}

void App::run() {

    m_textureHandle = m_wompRenderer->createTexture("../resources/kobeSilly.png");

    double counter = 0;

    double fpsTimer = 0.0;
    int frameCount = 0;

    while (!m_window->shouldClose()) {
        vov::DeltaTime::GetInstance().Update();
        m_window->pollEvents();

        counter += vov::DeltaTime::GetInstance().GetDeltaTime() * 10;

        // update counter text every frame
        std::string counterText = "Counter: " + std::to_string(static_cast<int>(counter));
        m_wompRenderer->destroyTexture(m_textHandle);
        m_textHandle = m_wompRenderer->RenderText(m_wompRenderer->m_font.get(), counterText);

        glm::vec2 size = m_wompRenderer->getTextureSize(m_textHandle);
        m_wompRenderer->drawTexture(m_textHandle, glm::vec2{10, 400}, size);

        m_wompRenderer->drawTexture(m_textureHandle, WP_Rect{0, 0, 128, 128}, WP_Rect{0, 0, 128, 128});

        m_wompRenderer->render();

        // FPS logic
        frameCount++;
        fpsTimer += vov::DeltaTime::GetInstance().GetDeltaTime();
        if (fpsTimer >= 1.0) {
            std::cout << "FPS: " << frameCount << std::endl;
            frameCount = 0;
            fpsTimer = 0.0;
        }
    }
    m_wompRenderer->waitIdle();
}
