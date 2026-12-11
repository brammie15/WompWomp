#ifndef INPUTAPP_H
#define INPUTAPP_H

#include <string>

#include "App.h"

class InputApp final : public App {
public:
    explicit InputApp(const AppContext& context);
    ~InputApp() override;

    void update(float dt) override;
    void draw() override;

    [[nodiscard]] bool wantsTextInput() const override { return true; }

private:
    womp::TextureHandle m_kobe{};
    glm::vec2 m_kobePosition{300.0f, 100.0f};
    float m_kobeSize{128.0f};
    std::string m_typed{};
};

#endif //INPUTAPP_H
