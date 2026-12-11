#include "ParticleSystem.h"

#include <algorithm>


Particle::Particle(const glm::vec2& pos, const glm::vec2& vel, const glm::vec4& col, float life)
    : position(pos), velocity(vel), color(col), lifespan(life) {}

void Particle::update(float deltaTime, const glm::vec2& gravity) {
    velocity += gravity * deltaTime;
    position += velocity * deltaTime;
    lifespan -= deltaTime;
}

ParticleSystem::ParticleSystem() {
    particles.reserve(PRELOAD_AMOUNT);
}

void ParticleSystem::emit(const Particle& particle) {
    particles.push_back(particle);
}

void ParticleSystem::update(float deltaTime) {
    for (auto& particle : particles) {
        particle.update(deltaTime, gravity);
    }
    particles.erase(
        std::ranges::remove_if(particles, [](const Particle& p) { return p.lifespan <= 0; }).begin(),
        particles.end()
    );
}