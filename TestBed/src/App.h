#ifndef APP_H
#define APP_H

#include <Womp.h>

// Owned by TestBed and shared by every app
struct AppContext {
    womp::Window& window;
    womp::WompRenderer& renderer;
    womp::FontHandle font;
    womp::FontHandle bigFont;
};

// Base class for the showcases. An app is created when it's switched to and destroyed when
// it's switched away from: load in the constructor, clean up in the destructor.
class App {
public:
    explicit App(const AppContext& context)
        : m_window(context.window), m_renderer(context.renderer), m_font(context.font), m_bigFont(context.bigFont) {}
    virtual ~App() = default;

    App(const App& other) = delete;
    App(App&& other) noexcept = delete;
    App& operator=(const App& other) = delete;
    App& operator=(App&& other) noexcept = delete;

    virtual void update(float /*dt*/) {}
    virtual void draw() = 0;

    // True turns off TestBed's letter shortcuts, so typing doesn't trigger them
    [[nodiscard]] virtual bool wantsTextInput() const { return false; }

protected:
    [[nodiscard]] const womp::Input& input() const { return m_window.getInput(); }

    womp::Window& m_window;
    womp::WompRenderer& m_renderer;
    womp::FontHandle m_font;
    womp::FontHandle m_bigFont;
};

#endif //APP_H
