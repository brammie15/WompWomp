#ifndef RECTSAPP_H
#define RECTSAPP_H

#include "App.h"

class RectsApp final : public App {
public:
    using App::App;

    void update(float dt) override;
    void draw() override;

private:
    float m_time{0.0f};
};

#endif //RECTSAPP_H
