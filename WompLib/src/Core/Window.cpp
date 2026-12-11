#include "Window.h"

#include <GLFW/glfw3.h>

#include <stdexcept>

namespace womp {
    Window::Window(int w, int h, const std::string& title): m_width(w), m_height(h) {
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
        glfwSetKeyCallback(m_window, keyCallback);
        glfwSetMouseButtonCallback(m_window, mouseButtonCallback);
        glfwSetScrollCallback(m_window, scrollCallback);
        glfwSetCharCallback(m_window, charCallback);
        glfwSetWindowFocusCallback(m_window, focusCallback);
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
        // GLFW is top-left/y down, drawing is bottom-left/y up
        self->m_input.onCursor({static_cast<float>(xpos), static_cast<float>(self->m_height - ypos)});
    }

    void Window::keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
        static_cast<Window*>(glfwGetWindowUserPointer(window))->m_input.onKey(key, action);
    }

    void Window::mouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/) {
        static_cast<Window*>(glfwGetWindowUserPointer(window))->m_input.onMouseButton(button, action);
    }

    void Window::scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
        static_cast<Window*>(glfwGetWindowUserPointer(window))->m_input.onScroll(
            {static_cast<float>(xoffset), static_cast<float>(yoffset)});
    }

    void Window::charCallback(GLFWwindow* window, unsigned int codepoint) {
        static_cast<Window*>(glfwGetWindowUserPointer(window))->m_input.onChar(codepoint);
    }

    void Window::focusCallback(GLFWwindow* window, int focused) {
        if (!focused) {
            static_cast<Window*>(glfwGetWindowUserPointer(window))->m_input.onFocusLost();
        }
    }

    bool Window::shouldClose() const {
        return glfwWindowShouldClose(m_window);
    }

    void Window::pollEvents() {
        m_input.beginFrame();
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
