#ifndef WINDOW_H
#define WINDOW_H

#include <string>
#include "VulkanLoader.h"

// #define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include "glm/vec2.hpp"

#include "Core/Input.h"


namespace womp {
    class Window {
    public:
        Window(int width, int height, const std::string &title);

        ~Window();

        Window(const Window &) = delete;

        Window &operator=(const Window &) = delete;

        [[nodiscard]] GLFWwindow *getGLFWwindow() const { return m_window; }
        [[nodiscard]] int getWidth() const { return m_width; }
        [[nodiscard]] int getHeight() const { return m_height; }
        [[nodiscard]] glm::vec2 getSize() const { return glm::vec2{m_width, m_height};}

        [[nodiscard]] bool shouldClose() const;

        [[nodiscard]] const Input &getInput() const { return m_input; }
        [[nodiscard]] glm::vec2 getMousePosition() const { return m_input.getMousePosition(); }

        VkSurfaceKHR createVulkanSurface(VkInstance instance) const;

        [[nodiscard]] bool wasResized() const { return m_framebufferResized; }
        void resetResizeFlag() { m_framebufferResized = false; }

        void pollEvents();

    private:
        static void framebufferResizeCallback(GLFWwindow *window, int width, int height);

        static void cursorPosCallback(GLFWwindow *window, double xpos, double ypos);

        static void keyCallback(GLFWwindow *window, int key, int scancode, int action, int mods);

        static void mouseButtonCallback(GLFWwindow *window, int button, int action, int mods);

        static void scrollCallback(GLFWwindow *window, double xoffset, double yoffset);

        static void charCallback(GLFWwindow *window, unsigned int codepoint);

        static void focusCallback(GLFWwindow *window, int focused);

        GLFWwindow *m_window = nullptr;
        int m_width = 0;
        int m_height = 0;
        bool m_framebufferResized = false;

        Input m_input{};
    };
}


#endif //WINDOW_H
