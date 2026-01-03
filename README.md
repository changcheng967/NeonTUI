# NeonUI - Z.ai Dashboard for 2026

A high-performance, single-header C++20 TUI library designed for 120FPS rendering with a built-in Z.ai AI coding dashboard interface.

## Features

- **120FPS Flicker-Free Rendering**: Double-buffered with smart delta-based updates
- **Zero Dependencies**: Header-only using `#define NEONUI_IMPLEMENTATION`
- **True-Color Support**: 24-bit RGB colors with neon presets
- **Z.ai Dashboard**: Built-in AI coding interface with thinking panel, code diff view, and status bar
- **Cache-Optimized**: alignas(64) framebuffers for maximum performance
- **Unicode Ready**: ASCII fallbacks for Windows compiler compatibility

## Quick Start

```cpp
#define NEONUI_IMPLEMENTATION
#include "neonui.h"

int main() {
    Neon::Renderer::EnableANSI();
    Neon::Renderer::HideCursor();
    Neon::Renderer::SetRawMode(true);
    
    Neon::Renderer renderer(100, 35);
    Neon::ZaiDashboard dashboard(100, 35);
    Neon::InputHandler input;
    
    bool running = true;
    while (running) {
        auto now = std::chrono::steady_clock::now();
        static auto lastTime = now;
        float deltaTime = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;
        
        while (input.HasInput()) {
            if (!dashboard.HandleInput(input.Poll())) {
                running = false;
            }
        }
        
        dashboard.Update(deltaTime);
        dashboard.Render(renderer);
        renderer.Present();
        
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
    
    return 0;
}
```

## Z.ai Dashboard Components

### ThinkingPanel (Left Zone)
- Displays GLM-4.7 `<thinking>` tokens in real-time
- Auto-scrolling for long AI outputs
- Purple neon theme for AI aesthetic

```cpp
auto& thinking = dashboard.GetThinkingPanel();
thinking.AddToken("Analyzing code...\n");
thinking.SetThinkingText("Complete analysis output");
```

### CodeDiffPanel (Center Zone)
- Shows code additions in **Neon Green** (`+`)
- Shows code deletions in **Neon Pink** (`-`)
- Neutral lines in White
- Scrollable diff view

```cpp
auto& diff = dashboard.GetCodeDiffPanel();
diff.AddDiff({CodeDiffPanel::DiffLine::Add, "void NewFunction() {"});
diff.AddDiff({CodeDiffPanel::DiffLine::Remove, "void OldFunction() {"});
```

### StatusBar (Bottom Zone)
- Token usage counter: `142000/200000`
- Z.ai Plan status (ACTIVE/IDLE)
- Current status message
- Dynamic color warnings

```cpp
auto& status = dashboard.GetStatusBar();
status.SetTokenCount(150000, 200000);
status.SetStatus("Generating code");
status.SetPlanActive(true);
```

## Available Components

### Color
```cpp
Neon::Color::NeonBlue()
Neon::Color::NeonPurple()
Neon::Color::NeonPink()
Neon::Color::NeonGreen()
Neon::Color::NeonOrange()
Neon::Color::Dark()
Neon::Color::Darker()
Neon::Color::White()
```

### Window, Gauge, GradientText
```cpp
Neon::Window win("Title", x, y, w, h);
Neon::Gauge gauge(value, max, "Label");
Neon::GradientText text("Neon Text");
```

### Pulse Animation
```cpp
Neon::Pulse pulse(2.0f, 0.5f, 0.5f);
float val = pulse.Update();
Color c = pulse.ColorPulse(Color::NeonBlue(), Color::NeonPink());
```

## Building with Visual Studio 2026

### Option 1: Using IDE
1. File → New → Project → Console App
2. Copy `neonui.h` and `example.cpp` to project
3. Project Properties:
   - C/C++ → Language → C++ Language Standard: `ISO C++20 Standard (/std:c++20)`
   - C/C++ → Command Line: Add `/utf-8`
4. Build and Run (F5)

### Option 2: Command Line
```cmd
cl /EHsc /std:c++20 /utf-8 example.cpp
```

## Running the Example

Run `example.exe` to see the Z.ai Dashboard in action:
- Left panel: AI thinking tokens (simulated)
- Center panel: Code diff with green/pink highlighting
- Bottom bar: Token counter and status

Press **ESC** to exit.

## Architecture

### Flicker-Free Rendering
The `Renderer::Present()` method implements:
1. Cell-by-cell comparison between back and front buffers
2. Cursor position tracking to skip redundant movements
3. Color batching to minimize ANSI sequences
4. Row-coalescing for consecutive cell updates
5. Minimal terminal output for smooth 120FPS

### Memory Layout
```cpp
alignas(64) std::vector<Cell> backBuffer_;  // Cache-aligned
alignas(64) std::vector<Cell> frontBuffer_; // Cache-aligned
```

## Requirements

- C++20 compliant compiler (Visual Studio 2026 recommended)
- Windows 10+ with ANSI terminal support
- Windows Terminal recommended for best color support

## License

Public domain / Unlicense

---

**Built for Z.ai Coding Plan 2026 - The future of software engineering.**
