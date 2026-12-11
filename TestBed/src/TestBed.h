#ifndef TESTBED_H
#define TESTBED_H

#include <cstddef>
#include <cstdint>
#include <memory>

#include <Womp.h>

#include "App.h"

class TestBed {
public:
    static constexpr uint32_t WIDTH = 1200;
    static constexpr uint32_t HEIGHT = 1000;

    TestBed();
    ~TestBed() = default;

    TestBed(const TestBed& other) = delete;
    TestBed(TestBed&& other) noexcept = delete;
    TestBed& operator=(const TestBed& other) = delete;
    TestBed& operator=(TestBed&& other) noexcept = delete;

    void run();

private:
    void switchTo(size_t index);
    void handleShortcuts();
    void drawOverlay() const;
    void updateFps(double dt);

    std::unique_ptr<womp::Window> m_window{};
    std::unique_ptr<womp::WompRenderer> m_renderer{};
    std::unique_ptr<App> m_app{};
    size_t m_appIndex{0};

    womp::FontHandle m_font{};
    womp::FontHandle m_bigFont{};

    bool m_frameCapEnabled{false};

    double m_fpsTimer{0.0};
    double m_consoleTimer{0.0};
    int m_frameCount{0};
    int m_lastFps{0};
};

#endif //TESTBED_H
