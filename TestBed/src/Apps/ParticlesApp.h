#ifndef PARTICLESAPP_H
#define PARTICLESAPP_H

#include <array>

#include "ParticleSystem.h"
#include "App.h"

class ParticlesApp final : public App {
public:
    using App::App;

    void update(float dt) override;
    void draw() override;

private:
    std::array<ParticleSystem, 10> m_systems;
};

#endif //PARTICLESAPP_H
