#include "ParticlesApp.h"

#include <cmath>

#include <glm/gtc/constants.hpp>
#include <glm/gtc/random.hpp>

void ParticlesApp::update(float dt) {
    constexpr float particleSpeed = 300.0f;

    const glm::vec2 screenCenter = m_window.getSize() * 0.5f;
    const glm::vec2 ringRadius = m_window.getSize() * 0.35f;
    for (size_t s{0}; s < m_systems.size(); ++s) {
        const float angle = glm::two_pi<float>() * static_cast<float>(s) / static_cast<float>(m_systems.size());
        const glm::vec2 emitPosition = screenCenter + ringRadius * glm::vec2{std::cos(angle), std::sin(angle)};
        const glm::vec4 color{glm::linearRand(0, 1), glm::linearRand(0, 1), glm::linearRand(0, 1), 255};

        for (int i{0}; i < 100; ++i) {
            m_systems[s].emit(Particle(emitPosition, glm::diskRand(particleSpeed), color, 10));
        }
    }

    for (auto& system : m_systems) {
        system.update(dt);
    }
}

void ParticlesApp::draw() {
    for (const auto& system : m_systems) {
        for (const auto& particle : system.particles) {
            m_renderer.drawRect(WP_Rect{particle.position.x, particle.position.y, 4, 4}, particle.color);
        }
    }
}
