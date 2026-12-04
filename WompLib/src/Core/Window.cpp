#include "Window.h"

#include <GLFW/glfw3.h>

#include <stdexcept>

namespace womp {
    Window::Window(int w, int h, const std::string& title): m_width(w), m_height(h), m_mousePosition(-1, -1) {
        if (!glfwInit()) {
            throw std::runtime_error("Failed to initialize GLFW");
        }

        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

        m_window = glfwCreateWindow(m_width, m_height, title.c_str(), nullptr, nullptr);
        if (!m_window) {
            throw std::runtime_error("Failed to create GLFW window");
        }

        glfwSetWindowUserPointer(m_window, this);
        glfwSetFramebufferSizeCallback(m_window, framebufferResizeCallback);
        glfwSetCursorPosCallback(m_window, cursorPosCallback);
    }

    Window::~Window() {
        if (m_window)
            glfwDestroyWindow(m_window);
        glfwTerminate();
    }

    void Window::framebufferResizeCallback(GLFWwindow* win, int width, int height) {
        const auto self = static_cast<Window*>(glfwGetWindowUserPointer(win));
        self->m_framebufferResized = true;
        self->m_width = width;
        self->m_height = height;
    }

    void Window::cursorPosCallback(GLFWwindow* window, double xpos, double ypos)
    {
        const auto self = static_cast<Window*>(glfwGetWindowUserPointer(window));
        self->m_mousePosition.x = xpos;
        self->m_mousePosition.y = self->m_height - ypos;
    }

    bool Window::shouldClose() const {
        return glfwWindowShouldClose(m_window);
    }

    void Window::pollEvents() {
        glfwPollEvents();
    }

    VkSurfaceKHR Window::createVulkanSurface(VkInstance instance) const {
        VkSurfaceKHR surface;
        if (glfwCreateWindowSurface(instance, m_window, nullptr, &surface) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create Vulkan surface");
        }
        return surface;
    }
}
