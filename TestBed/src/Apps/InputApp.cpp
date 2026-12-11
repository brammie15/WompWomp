#include "InputApp.h"

#include <algorithm>
#include <array>

InputApp::InputApp(const AppContext& context) : App(context) {
    m_kobe = m_renderer.createTexture("../resources/kobeSilly.png");
}

InputApp::~InputApp() {
    m_renderer.destroyTexture(m_kobe);
}

void InputApp::update(float dt) {
    constexpr float kobeSpeed = 300.0f;
    const glm::vec2 move{
        std::clamp(input().getAxis(womp::Key::A, womp::Key::D) + input().getAxis(womp::Key::Left, womp::Key::Right), -1.0f, 1.0f),
        std::clamp(input().getAxis(womp::Key::S, womp::Key::W) + input().getAxis(womp::Key::Down, womp::Key::Up), -1.0f, 1.0f),
    };
    m_kobePosition += move * kobeSpeed * dt;
    m_kobeSize = std::clamp(m_kobeSize + input().getScrollDelta().y * 16.0f, 32.0f, 512.0f);

    if (input().isMousePressed(womp::MouseButton::Left)) {
        m_kobePosition = m_window.getMousePosition() - glm::vec2{m_kobeSize * 0.5f}; // centred on the cursor
    }

    m_typed += input().getTypedText();
    if (input().isKeyRepeated(womp::Key::Backspace) && !m_typed.empty()) {
        m_typed.pop_back();
    }
}

void InputApp::draw() {
    m_renderer.drawTexture(m_kobe, m_kobePosition, glm::vec2{m_kobeSize});

    m_renderer.drawText(m_font, "WASD / arrows: move", glm::vec2{20, 600});
    m_renderer.drawText(m_font, "Click: teleport   Scroll: resize", glm::vec2{20, 560});
    m_renderer.drawText(m_font, "Typed: " + m_typed + "_", glm::vec2{20, 500}, glm::vec4{0.5f, 1.0f, 0.6f, 1.0f});

    constexpr std::array buttons{womp::MouseButton::Left, womp::MouseButton::Middle, womp::MouseButton::Right};
    for (size_t i{0}; i < buttons.size(); ++i) {
        const glm::vec4 color = input().isMouseDown(buttons[i]) ? glm::vec4{0.5f, 1.0f, 0.6f, 1.0f} : glm::vec4{0.2f, 0.2f, 0.2f, 1.0f};
        m_renderer.drawRect(WP_Rect{20.0f + static_cast<float>(i) * 50.0f, 420, 40, 50}, color);
    }

    const glm::vec2 mouse = m_window.getMousePosition();
    m_renderer.drawText(m_font, "Mouse is at: " + std::to_string(static_cast<int>(mouse.x)) + ":" + std::to_string(static_cast<int>(mouse.y)), mouse);
}
