#ifndef WINDOW_H
#define WINDOW_H

#include <string>
#include "VulkanLoader.h"

// #define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include "glm/vec2.hpp"


namespace womp
{
    class Window
    {
    public:
        Window(int width, int height, const std::string& title);
        ~Window();

        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;

        [[nodiscard]] GLFWwindow* getGLFWwindow() const { return m_window; }
        [[nodiscard]] int getWidth() const { return m_width; }
        [[nodiscard]] int getHeight() const { return m_height; }
        [[nodiscard]] bool shouldClose() const;

        [[nodiscard]] glm::vec2 getMousePosition() const { return m_mousePosition; };

        VkSurfaceKHR createVulkanSurface(VkInstance instance) const;

        [[nodiscard]] bool wasResized() const { return m_framebufferResized; }
        void resetResizeFlag() { m_framebufferResized = false; }

        void pollEvents();

    private:
        static void framebufferResizeCallback(GLFWwindow* window, int width, int height);
        static void cursorPosCallback(GLFWwindow* window, double xpos, double ypos);

        GLFWwindow* m_window = nullptr;
        int m_width = 0;
        int m_height = 0;
        bool m_framebufferResized = false;

        glm::vec2 m_mousePosition{};
    };
}


#endif //WINDOW_H
