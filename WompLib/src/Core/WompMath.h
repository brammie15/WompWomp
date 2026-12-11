#ifndef WOMPMATH_H
#define WOMPMATH_H

#if __has_include(<glm/glm.hpp>)
#include <glm/glm.hpp>
#else
#include <glm.hpp>
#endif

struct WP_Rect {
    float x, y, width, height;

    WP_Rect() = default;
    WP_Rect(float x, float y, float width, float height) : x(x), y(y), width(width), height(height) {}
    WP_Rect(glm::vec2 position, glm::vec2 size) : x(position.x), y(position.y), width(size.x), height(size.y) {}

    [[nodiscard]] glm::vec2 position() const { return {x, y}; }
    [[nodiscard]] glm::vec2 size() const { return {width, height}; }

    [[nodiscard]] glm::vec4 toVec4() const { return {x, y, width, height}; }

    static WP_Rect fromVec4(const glm::vec4& v) {
        return WP_Rect{v.x, v.y, v.z, v.w};
    }
};

#endif //WOMPMATH_H
