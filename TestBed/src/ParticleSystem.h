#ifndef WOMPLIB_PARTICLESYSTEM_H
#define WOMPLIB_PARTICLESYSTEM_H

#include <array>
#include <vector>
#include <glm/glm.hpp>

struct Particle {
    glm::vec2 position;
    glm::vec2 velocity;
    glm::vec4 color;
    float lifespan;

    Particle(const glm::vec2& pos, const glm::vec2& vel, const glm::vec4& col, float life);
    void update(float deltaTime, const glm::vec2& gravity);
};

class ParticleSystem {
public:
    explicit ParticleSystem();
    static constexpr int PRELOAD_AMOUNT = 2000;
    // Pixels per second squared, y is up
    glm::vec2 gravity{0.0f, -500.0f};
    std::vector<Particle> particles;

    void emit(const Particle& particle);
    void update(float deltaTime);
};


#endif //WOMPLIB_PARTICLESYSTEM_H
