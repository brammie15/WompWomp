#ifndef TEXTAPP_H
#define TEXTAPP_H

#include "App.h"

class TextApp final : public App {
public:
    using App::App;

    void update(float dt) override;
    void draw() override;

private:
    float m_time{0.0f};
    int m_counter{0};
};

#endif //TEXTAPP_H
