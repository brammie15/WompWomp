#include "Input.h"

#include <GLFW/glfw3.h>

namespace womp {
    static_assert(Input::KeyCount == GLFW_KEY_LAST + 1, "KeyCount must cover every GLFW key");
    static_assert(Input::MouseButtonCount == GLFW_MOUSE_BUTTON_LAST + 1, "MouseButtonCount must cover every GLFW button");
    static_assert(static_cast<int>(Key::Menu) == GLFW_KEY_MENU, "Key values must match GLFW");
    static_assert(static_cast<int>(Key::Escape) == GLFW_KEY_ESCAPE, "Key values must match GLFW");
    static_assert(static_cast<int>(Key::F12) == GLFW_KEY_F12, "Key values must match GLFW");
    static_assert(static_cast<int>(Key::Keypad0) == GLFW_KEY_KP_0, "Key values must match GLFW");
    static_assert(static_cast<int>(Key::KeypadEqual) == GLFW_KEY_KP_EQUAL, "Key values must match GLFW");

    void Input::beginFrame() {
        for (auto& key : m_keys) {
            key.pressed = key.released = key.repeated = false;
        }
        for (auto& button : m_mouse) {
            button.pressed = button.released = button.repeated = false;
        }
        m_previousMousePosition = m_mousePosition;
        m_scrollDelta = glm::vec2(0.0f);
        m_typedText.clear();
    }

    void Input::apply(ButtonState& state, int action) {
        switch (action) {
            case GLFW_PRESS:
                state.down = true;
                state.pressed = true;
                break;
            case GLFW_RELEASE:
                state.down = false;
                state.released = true;
                break;
            case GLFW_REPEAT:
                state.repeated = true;
                break;
            default:
                break;
        }
    }

    void Input::onKey(int key, int action) {
        // GLFW_KEY_UNKNOWN (-1) for keys it has no code for
        if (key >= 0 && key < KeyCount) {
            apply(m_keys[key], action);
        }
    }

    void Input::onMouseButton(int button, int action) {
        if (button >= 0 && button < MouseButtonCount) {
            apply(m_mouse[button], action);
        }
    }

    void Input::onCursor(glm::vec2 position) {
        // First event: no jump from (-1, -1) in getMouseDelta
        if (m_mousePosition.x < 0.0f && m_mousePosition.y < 0.0f) {
            m_previousMousePosition = position;
        }
        m_mousePosition = position;
    }

    void Input::onScroll(glm::vec2 offset) {
        m_scrollDelta += offset;
    }

    void Input::onChar(unsigned int codepoint) {
        // Encode the codepoint as UTF-8
        if (codepoint < 0x80) {
            m_typedText += static_cast<char>(codepoint);
        } else if (codepoint < 0x800) {
            m_typedText += static_cast<char>(0xC0 | (codepoint >> 6));
            m_typedText += static_cast<char>(0x80 | (codepoint & 0x3F));
        } else if (codepoint < 0x10000) {
            m_typedText += static_cast<char>(0xE0 | (codepoint >> 12));
            m_typedText += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
            m_typedText += static_cast<char>(0x80 | (codepoint & 0x3F));
        } else {
            m_typedText += static_cast<char>(0xF0 | (codepoint >> 18));
            m_typedText += static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F));
            m_typedText += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
            m_typedText += static_cast<char>(0x80 | (codepoint & 0x3F));
        }
    }

    void Input::onFocusLost() {
        // Alt-tabbing away while holding a key never sends its release, so let go of
        // everything instead of leaving keys stuck down
        for (auto& key : m_keys) {
            if (key.down) {
                key.down = false;
                key.released = true;
            }
        }
        for (auto& button : m_mouse) {
            if (button.down) {
                button.down = false;
                button.released = true;
            }
        }
    }
}
