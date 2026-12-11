#include "SpritesApp.h"

#include <array>
#include <cmath>
#include <cstdint>

SpritesApp::SpritesApp(const AppContext& context) : App(context) {
    m_kobe = m_renderer.createTexture("../resources/kobeSilly.png");
    m_cat = m_renderer.createTexture("../resources/cat.png");

    constexpr std::uint32_t black = 0xFF000000;
    constexpr std::uint32_t magenta = 0xFFFF00FF;
    const std::array<std::uint32_t, 4> pixels{black, magenta, magenta, black};
    m_checker = m_renderer.createTexture(glm::vec2{2, 2}, pixels.data());
}

SpritesApp::~SpritesApp() {
    m_renderer.destroyTexture(m_kobe);
    m_renderer.destroyTexture(m_cat);
    m_renderer.destroyTexture(m_checker);
}

void SpritesApp::update(float dt) {
    m_time += dt;
}

void SpritesApp::draw() {
    const auto label = [this](const char* text, float x, float y) {
        m_renderer.drawText(m_font, text, glm::vec2{x, y - 30});
    };
    constexpr glm::vec2 size{128, 128};
    const glm::vec2 kobeSize = m_renderer.getTextureSize(m_kobe);
    const WP_Rect wholeKobe{glm::vec2{0}, kobeSize};

    m_renderer.drawTexture(m_kobe, glm::vec2{60, 600}, size);
    label("Whole", 60, 600);
    m_renderer.drawTexture(m_kobe, WP_Rect{kobeSize * 0.25f, kobeSize * 0.5f}, WP_Rect{glm::vec2{280, 600}, size});
    label("Cropped", 280, 600);
    m_renderer.drawTexture(m_checker, glm::vec2{500, 600}, size);
    label("Pixels", 500, 600);
    m_renderer.drawTexture(m_kobe, wholeKobe, WP_Rect{glm::vec2{720, 600}, size}, m_time);
    label("Rotated", 720, 600);

    m_renderer.drawTexture(m_kobe, glm::vec2{60, 380}, size);
    label("Normal", 60, 380);
    m_renderer.drawTexture(m_kobe, glm::vec2{280, 380}, size, womp::Flip::Horizontal);
    label("Flip X", 280, 380);
    m_renderer.drawTexture(m_kobe, glm::vec2{500, 380}, size, womp::Flip::Vertical);
    label("Flip Y", 500, 380);
    m_renderer.drawTexture(m_kobe, glm::vec2{720, 380}, size, womp::Flip::Both);
    label("Flip both", 720, 380);

    m_renderer.drawTexture(m_kobe, glm::vec2{60, 160}, size, glm::vec4{1.0f, 0.3f, 0.3f, 1.0f});
    label("Tinted", 60, 160);
    m_renderer.drawTexture(m_kobe, glm::vec2{280, 160}, size, glm::vec4{1.0f, 1.0f, 1.0f, 0.5f + 0.5f * std::sin(m_time * 2.0f)});
    label("Fading", 280, 160);
    m_renderer.drawTexture(m_cat, glm::vec2{500, 160}, size);
    label("Transparent", 500, 160);
}
