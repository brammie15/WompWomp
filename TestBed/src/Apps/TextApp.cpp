#include "TextApp.h"

#include <cmath>
#include <string>

void TextApp::update(float dt) {
    m_time += dt;
    m_counter += 1;
}

void TextApp::draw() {
    const glm::vec2 screen = m_window.getSize();

    const std::string title = "Womp Womp";
    const glm::vec2 titleSize = m_renderer.measureText(m_bigFont, title);
    const glm::vec2 titlePosition{(screen.x - titleSize.x) * 0.5f, screen.y * 0.6f};
    m_renderer.drawRect(WP_Rect{titlePosition - glm::vec2{20}, titleSize + glm::vec2{40}}, glm::vec4{0.15f, 0.15f, 0.3f, 1.0f});
    m_renderer.drawText(m_bigFont, title, titlePosition);

    m_renderer.drawText(m_font, "tinted text", glm::vec2{20, 350}, glm::vec4{1.0f, 0.8f, 0.2f, 1.0f});
    m_renderer.drawText(m_font, "Counter: " + std::to_string(m_counter), glm::vec2{20, 300});
    m_renderer.drawText(m_font, "Wobbling", glm::vec2{60.0f + 40.0f * std::cos(m_time * 3.0f), 250});

    const std::string rainbow = "One colour per letter";
    glm::vec2 pen{20, 200};
    for (size_t i{0}; i < rainbow.size(); ++i) {
        const float phase = m_time * 3.0f + static_cast<float>(i) * 0.4f;
        const glm::vec4 color{0.6f + 0.4f * std::sin(phase), 0.6f + 0.4f * std::sin(phase + 2.1f), 0.6f + 0.4f * std::sin(phase + 4.2f), 1.0f};
        const std::string letter(1, rainbow[i]);
        m_renderer.drawText(m_font, letter, pen, color);
        pen.x += m_renderer.measureText(m_font, letter).x;
    }
}
