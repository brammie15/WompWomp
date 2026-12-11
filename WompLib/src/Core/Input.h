#ifndef WOMP_INPUT_H
#define WOMP_INPUT_H

#include <array>
#include <string>

#include "glm/vec2.hpp"

namespace womp {

    enum class Key : int {
        Space = 32, Apostrophe = 39, Comma = 44, Minus = 45, Period = 46, Slash = 47,
        Num0 = 48, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
        Semicolon = 59, Equal = 61,
        A = 65, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
        LeftBracket = 91, Backslash = 92, RightBracket = 93, GraveAccent = 96,
        Escape = 256, Enter, Tab, Backspace, Insert, Delete,
        Right = 262, Left, Down, Up, PageUp, PageDown, Home, End,
        CapsLock = 280, ScrollLock, NumLock, PrintScreen, Pause,
        F1 = 290, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
        Keypad0 = 320, Keypad1, Keypad2, Keypad3, Keypad4, Keypad5, Keypad6, Keypad7, Keypad8, Keypad9,
        KeypadDecimal, KeypadDivide, KeypadMultiply, KeypadSubtract, KeypadAdd, KeypadEnter, KeypadEqual,
        LeftShift = 340, LeftControl, LeftAlt, LeftSuper, RightShift, RightControl, RightAlt, RightSuper, Menu,
    };

    enum class MouseButton : int {
        Left = 0, Right = 1, Middle = 2, Button4 = 3, Button5 = 4,
    };

    class Input {
    public:
        static constexpr int KeyCount = 349; // GLFW_KEY_LAST + 1
        static constexpr int MouseButtonCount = 8; // GLFW_MOUSE_BUTTON_LAST + 1

        [[nodiscard]] bool isKeyDown(Key key) const { return m_keys[index(key)].down; }
        [[nodiscard]] bool isKeyPressed(Key key) const { return m_keys[index(key)].pressed; }
        [[nodiscard]] bool isKeyReleased(Key key) const { return m_keys[index(key)].released; }
        [[nodiscard]] bool isKeyRepeated(Key key) const { return m_keys[index(key)].pressed || m_keys[index(key)].repeated; }

        [[nodiscard]] bool isMouseDown(MouseButton button) const { return m_mouse[index(button)].down; }
        [[nodiscard]] bool isMousePressed(MouseButton button) const { return m_mouse[index(button)].pressed; }
        [[nodiscard]] bool isMouseReleased(MouseButton button) const { return m_mouse[index(button)].released; }

        [[nodiscard]] glm::vec2 getMousePosition() const { return m_mousePosition; }
        [[nodiscard]] glm::vec2 getMouseDelta() const { return m_mousePosition - m_previousMousePosition; }
        [[nodiscard]] glm::vec2 getScrollDelta() const { return m_scrollDelta; }

        [[nodiscard]] const std::string& getTypedText() const { return m_typedText; }

        [[nodiscard]] float getAxis(Key negative, Key positive) const {
            return (isKeyDown(positive) ? 1.0f : 0.0f) - (isKeyDown(negative) ? 1.0f : 0.0f);
        }

    private:
        friend class Window;

        struct ButtonState {
            bool down{false};
            bool pressed{false};
            bool released{false};
            bool repeated{false};
        };

        static int index(Key key) { return static_cast<int>(key); }
        static int index(MouseButton button) { return static_cast<int>(button); }

        void beginFrame();
        void onKey(int key, int action);
        void onMouseButton(int button, int action);
        void onCursor(glm::vec2 position);
        void onScroll(glm::vec2 offset);
        void onChar(unsigned int codepoint);
        void onFocusLost();

        static void apply(ButtonState& state, int action);

        std::array<ButtonState, KeyCount> m_keys{};
        std::array<ButtonState, MouseButtonCount> m_mouse{};

        glm::vec2 m_mousePosition{-1.0f, -1.0f};
        glm::vec2 m_previousMousePosition{-1.0f, -1.0f};
        glm::vec2 m_scrollDelta{0.0f};
        std::string m_typedText{};
    };
}

#endif //WOMP_INPUT_H
