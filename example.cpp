#define NEONUI_IMPLEMENTATION
#include "neonui.h"

int main() {
    Neon::Renderer::EnableANSI();
    Neon::Renderer::HideCursor();
    Neon::Renderer::SetRawMode(true);
    
    int width = 100;
    int height = 35;
    
    Neon::Renderer renderer(width, height);
    Neon::ZaiDashboard dashboard(width, height);
    Neon::InputHandler input;
    
    auto lastTime = std::chrono::steady_clock::now();
    bool running = true;
    
    #ifdef _WIN32
    system("cls");
    #else
    system("clear");
    #endif
    
    while (running) {
        auto now = std::chrono::steady_clock::now();
        float deltaTime = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;
        
        while (input.HasInput()) {
            Neon::InputEvent event = input.Poll();
            if (!dashboard.HandleInput(event)) {
                running = false;
            }
        }
        
        dashboard.Update(deltaTime);
        dashboard.Render(renderer);
        renderer.Present();
        
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
    
    Neon::Renderer::ShowCursor();
    Neon::Renderer::SetRawMode(false);
    
    return 0;
}
