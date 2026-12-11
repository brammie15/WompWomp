#ifndef SPRITESAPP_H
#define SPRITESAPP_H

#include "App.h"

class SpritesApp final : public App {
public:
    explicit SpritesApp(const AppContext& context);
    ~SpritesApp() override;

    void update(float dt) override;
    void draw() override;

private:
    womp::TextureHandle m_kobe{};
    womp::TextureHandle m_cat{};
    womp::TextureHandle m_checker{};
    float m_time{0.0f};
};

#endif //SPRITESAPP_H
