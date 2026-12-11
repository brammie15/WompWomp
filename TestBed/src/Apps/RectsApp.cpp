#include "RectsApp.h"

#include <cmath>

void RectsApp::update(float dt) {
    m_time += dt;
}

void RectsApp::draw() {
    m_renderer.drawText(m_font, "Overlapping", glm::vec2{60, 720});
    m_renderer.drawRect(WP_Rect{60, 520, 200, 120}, glm::vec4{1.0f, 0.2f, 0.2f, 1.0f});
    m_renderer.drawRect(WP_Rect{140, 570, 200, 120}, glm::vec4{0.2f, 1.0f, 0.2f, 0.5f});
    m_renderer.drawRect(WP_Rect{220, 490, 200, 120}, glm::vec4{0.2f, 0.4f, 1.0f, 0.5f});

    m_renderer.drawText(m_font, "Rotating", glm::vec2{600, 720});
    for (int i{0}; i < 5; ++i) {
        const float inset = static_cast<float>(i) * 20.0f;
        const float shade = 1.0f - static_cast<float>(i) * 0.18f;
        m_renderer.drawRect(WP_Rect{600 + inset, 480 + inset, 200 - inset * 2.0f, 200 - inset * 2.0f},
                            glm::vec4{shade, 0.6f * shade, 0.1f, 1.0f}, m_time * (1.0f + static_cast<float>(i) * 0.3f));
    }

    m_renderer.drawText(m_font, "Animated bars", glm::vec2{60, 400});
    for (int i{0}; i < 24; ++i) {
        const auto x = static_cast<float>(i);
        const float height = 130.0f + 120.0f * std::sin(m_time * 2.0f + x * 0.4f);
        m_renderer.drawRect(WP_Rect{60 + x * 34.0f, 100, 28, height}, glm::vec4{x / 24.0f, 0.5f, 1.0f - x / 24.0f, 1.0f});
    }
}
