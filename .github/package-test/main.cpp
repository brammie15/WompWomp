#include <Womp.h>

// Only has to link, the CI machines have no GPU to run it on
int main() {
    womp::Window window(640, 480, "Package test");
    womp::WompRenderer renderer(window);
    const womp::FontHandle font = renderer.createFont("font.otf");
    renderer.drawRect(WP_Rect{0, 0, 10, 10}, glm::vec4{1.0f});
    renderer.drawText(font, "Womp", glm::vec2{0.0f});
    renderer.render();
}
