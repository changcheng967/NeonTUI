#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <cmath>
#include <chrono>
#include <vector>
#include <array>
#include <atomic>
#include <algorithm>
#include <bit>
#include <thread>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <conio.h>
#endif

namespace Neon {

struct Color {
    uint8_t r, g, b;
    
    constexpr Color(uint8_t red = 0, uint8_t green = 0, uint8_t blue = 0)
        : r(red), g(green), b(blue) {}
    
    static constexpr Color FromRGB(uint8_t r, uint8_t g, uint8_t b) { return Color(r, g, b); }
    
    static constexpr Color NeonBlue() { return Color(0, 255, 255); }
    static constexpr Color NeonPurple() { return Color(255, 0, 255); }
    static constexpr Color NeonPink() { return Color(255, 0, 128); }
    static constexpr Color NeonGreen() { return Color(0, 255, 128); }
    static constexpr Color NeonOrange() { return Color(255, 128, 0); }
    static constexpr Color Dark() { return Color(15, 15, 25); }
    static constexpr Color Darker() { return Color(8, 8, 12); }
    static constexpr Color White() { return Color(255, 255, 255); }
};

struct Cell {
    uint32_t codepoint;
    Color fg;
    Color bg;
    
    constexpr Cell(uint32_t cp = ' ', Color fg = Color::White(), Color bg = Color::Darker())
        : codepoint(cp), fg(fg), bg(bg) {}
    
    bool operator==(const Cell& other) const {
        return codepoint == other.codepoint && 
               fg.r == other.fg.r && fg.g == other.fg.g && fg.b == other.fg.b &&
               bg.r == other.bg.r && bg.g == other.bg.g && bg.b == other.bg.b;
    }
};

class Renderer {
public:
    Renderer(int width, int height);
    ~Renderer();
    
    void Clear();
    Cell& GetCell(int x, int y);
    const Cell& GetCell(int x, int y) const;
    
    void SetCursor(int x, int y);
    void SetColor(Color fg, Color bg);
    void DrawChar(char c);
    void DrawChar(uint32_t cp);
    void DrawText(std::string_view text);
    void DrawRect(int x, int y, int w, int h, Color color);
    void FillRect(int x, int y, int w, int h, Color fg, Color bg);
    
    void Present();
    
    int Width() const { return width_; }
    int Height() const { return height_; }
    
    static void EnableANSI();
    static void HideCursor();
    static void ShowCursor();
    static void SetRawMode(bool enable);

private:
    alignas(64) std::vector<Cell> backBuffer_;
    alignas(64) std::vector<Cell> frontBuffer_;
    int width_;
    int height_;
    int cursorX_;
    int cursorY_;
    Color lastFg_;
    Color lastBg_;
    std::string renderBuffer_;
    
    static void FlushANSI(std::string_view seq);
};

struct InputEvent {
    enum Type { None, Key, Mouse, Resize };
    Type type;
    
    struct KeyEvent {
        int keycode;
        bool pressed;
        bool ctrl;
        bool shift;
    } key;
    
    struct MouseEvent {
        int x, y;
        int button;
        bool pressed;
    } mouse;
    
    static InputEvent MakeKey(int keycode, bool pressed = true, bool ctrl = false, bool shift = false) {
        InputEvent e; e.type = Key; e.key = {keycode, pressed, ctrl, shift}; return e;
    }
    
    static InputEvent MakeMouse(int x, int y, int button, bool pressed) {
        InputEvent e; e.type = Mouse; e.mouse = {x, y, button, pressed}; return e;
    }
};

class InputHandler {
public:
    InputHandler();
    ~InputHandler();
    
    bool HasInput() const;
    InputEvent Poll();
    
private:
#ifdef _WIN32
    HANDLE hConsole_;
    HANDLE hInput_;
    DWORD originalMode_;
#endif
};

class Pulse {
public:
    Pulse(float frequency = 1.0f, float amplitude = 1.0f, float offset = 0.0f);
    
    void SetFrequency(float f) { frequency_ = f; }
    void SetAmplitude(float a) { amplitude_ = a; }
    void SetOffset(float o) { offset_ = o; }
    
    float Update();
    Color ColorPulse(Color c1, Color c2);
    
private:
    std::chrono::steady_clock::time_point startTime_;
    float frequency_;
    float amplitude_;
    float offset_;
};

class Window {
public:
    Window(std::string_view title, int x, int y, int w, int h);
    
    void Render(Renderer& renderer);
    void SetPosition(int x, int y);
    void SetSize(int w, int h);
    
private:
    std::string title_;
    int x_, y_, w_, h_;
    Color borderColor_;
    Color titleColor_;
};

class Gauge {
public:
    Gauge(float value, float max, std::string_view label = "");
    
    void Render(Renderer& renderer, int x, int y, int width);
    void SetValue(float v) { value_ = v; }
    void SetColor(Color c) { color_ = c; }
    
private:
    float value_;
    float max_;
    std::string label_;
    Color color_;
};

class GradientText {
public:
    GradientText(std::string_view text);
    
    void Render(Renderer& renderer, int x, int y, Color start, Color end);
    void SetText(std::string_view text) { text_ = text; }
    
private:
    std::string text_;
    Color InterpolateColor(Color c1, Color c2, float t) const;
};

class Dashboard {
public:
    Dashboard(int width, int height);
    
    void Update(float deltaTime);
    void Render(Renderer& renderer);
    bool HandleInput(const InputEvent& event);
    
private:
    int width_, height_;
    float cpuUsage_;
    float memoryUsage_;
    float networkUsage_;
    Pulse pulse_;
    
    std::vector<Window> windows_;
    Gauge cpuGauge_;
    Gauge memoryGauge_;
    Gauge networkGauge_;
    GradientText title_;
    
    void UpdateSimulatedStats(float deltaTime);
};

#ifdef NEONUI_IMPLEMENTATION

namespace {

constexpr char ESC[] = "\x1b";

std::string FormatANSI(std::string_view fmt) {
    std::string result;
    result.reserve(32);
    result += ESC;
    result += fmt;
    return result;
}

std::string CursorPos(int x, int y) {
    return FormatANSI("[" + std::to_string(y) + ";" + std::to_string(x) + "H");
}

std::string SetColorRGB(Color fg, Color bg) {
    return FormatANSI("[38;2;" + std::to_string(fg.r) + ";" + std::to_string(fg.g) + ";" + std::to_string(fg.b) + 
                      ";48;2;" + std::to_string(bg.r) + ";" + std::to_string(bg.g) + ";" + std::to_string(bg.b) + "m");
}

std::string HideCursorSeq() {
    return FormatANSI("[?25l");
}

std::string ShowCursorSeq() {
    return FormatANSI("[?25h");
}

}

Renderer::Renderer(int width, int height)
    : width_(width), height_(height), cursorX_(0), cursorY_(0), lastFg_(255, 255, 255), lastBg_(0, 0, 0) {
    backBuffer_.resize(width * height);
    frontBuffer_.resize(width * height);
    renderBuffer_.reserve(width * height * 32);
    
    Clear();
    std::copy(backBuffer_.begin(), backBuffer_.end(), frontBuffer_.begin());
}

Renderer::~Renderer() {
    ShowCursor();
    SetRawMode(false);
}

void Renderer::Clear() {
    for (auto& cell : backBuffer_) {
        cell = Cell(' ', Color::White(), Color::Darker());
    }
}

Cell& Renderer::GetCell(int x, int y) {
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= width_) x = width_ - 1;
    if (y >= height_) y = height_ - 1;
    return backBuffer_[y * width_ + x];
}

const Cell& Renderer::GetCell(int x, int y) const {
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= width_) x = width_ - 1;
    if (y >= height_) y = height_ - 1;
    return frontBuffer_[y * width_ + x];
}

void Renderer::SetCursor(int x, int y) {
    cursorX_ = x;
    cursorY_ = y;
}

void Renderer::SetColor(Color fg, Color bg) {
    lastFg_ = fg;
    lastBg_ = bg;
}

void Renderer::DrawChar(char c) {
    if (cursorX_ >= 0 && cursorX_ < width_ && cursorY_ >= 0 && cursorY_ < height_) {
        GetCell(cursorX_, cursorY_) = Cell(c, lastFg_, lastBg_);
    }
    cursorX_++;
}

void Renderer::DrawChar(uint32_t cp) {
    if (cursorX_ >= 0 && cursorX_ < width_ && cursorY_ >= 0 && cursorY_ < height_) {
        GetCell(cursorX_, cursorY_) = Cell(cp, lastFg_, lastBg_);
    }
    cursorX_++;
}

void Renderer::DrawText(std::string_view text) {
    for (char c : text) {
        if (c == '\n') {
            cursorX_ = 0;
            cursorY_++;
        } else {
            DrawChar(c);
        }
    }
}

void Renderer::DrawRect(int x, int y, int w, int h, Color color) {
    for (int j = y; j < y + h; ++j) {
        for (int i = x; i < x + w; ++i) {
            if (i >= 0 && i < width_ && j >= 0 && j < height_) {
                Cell& cell = GetCell(i, j);
                cell.bg = color;
            }
        }
    }
}

void Renderer::FillRect(int x, int y, int w, int h, Color fg, Color bg) {
    SetCursor(x, y);
    SetColor(fg, bg);
    for (int j = y; j < y + h; ++j) {
        cursorX_ = x;
        cursorY_ = j;
        for (int i = x; i < x + w; ++i) {
            DrawChar(' ');
        }
    }
}

void Renderer::Present() {
    renderBuffer_.clear();
    
    int lastX = -1;
    int lastY = -1;
    Color lastFg = Color(-1, -1, -1);
    Color lastBg = Color(-1, -1, -1);
    
    for (int y = 0; y < height_; ++y) {
        int rowChangeCount = 0;
        for (int x = 0; x < width_; ++x) {
            size_t idx = y * width_ + x;
            if (!(backBuffer_[idx] == frontBuffer_[idx])) {
                rowChangeCount++;
            }
        }
        
        if (rowChangeCount == 0) continue;
        
        for (int x = 0; x < width_; ++x) {
            size_t idx = y * width_ + x;
            const Cell& newCell = backBuffer_[idx];
            const Cell& oldCell = frontBuffer_[idx];
            
            if (newCell == oldCell) continue;
            
            if (y != lastY || x != lastX + 1) {
                renderBuffer_ += CursorPos(x + 1, y + 1);
                lastX = x;
                lastY = y;
            }
            
            if (!(newCell.fg.r == lastFg.r && newCell.fg.g == lastFg.g && newCell.fg.b == lastFg.b &&
                  newCell.bg.r == lastBg.r && newCell.bg.g == lastBg.g && newCell.bg.b == lastBg.b)) {
                renderBuffer_ += SetColorRGB(newCell.fg, newCell.bg);
                lastFg = newCell.fg;
                lastBg = newCell.bg;
            }
            
            if (newCell.codepoint < 128) {
                renderBuffer_ += static_cast<char>(newCell.codepoint);
            } else {
                renderBuffer_ += '?';
            }
            
            lastX = x;
        }
    }
    
    std::copy(backBuffer_.begin(), backBuffer_.end(), frontBuffer_.begin());
    
    if (!renderBuffer_.empty()) {
        #ifdef _WIN32
        DWORD written;
        WriteConsoleA(GetStdHandle(STD_OUTPUT_HANDLE), renderBuffer_.data(), 
                      static_cast<DWORD>(renderBuffer_.size()), &written, nullptr);
        #else
        fwrite(renderBuffer_.data(), 1, renderBuffer_.size(), stdout);
        fflush(stdout);
        #endif
    }
}

void Renderer::FlushANSI(std::string_view seq) {
    #ifdef _WIN32
    DWORD written;
    WriteConsoleA(GetStdHandle(STD_OUTPUT_HANDLE), seq.data(), 
                  static_cast<DWORD>(seq.size()), &written, nullptr);
    #else
    fwrite(seq.data(), 1, seq.size(), stdout);
    fflush(stdout);
    #endif
}

void Renderer::EnableANSI() {
    #ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(hOut, &mode);
    mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, mode);
    #endif
}

void Renderer::HideCursor() {
    FlushANSI(HideCursorSeq());
}

void Renderer::ShowCursor() {
    FlushANSI(ShowCursorSeq());
}

void Renderer::SetRawMode(bool enable) {
    #ifdef _WIN32
    HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(hIn, &mode);
    if (enable) {
        mode &= ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT);
        mode |= ENABLE_WINDOW_INPUT | ENABLE_MOUSE_INPUT;
    } else {
        mode |= ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT;
        mode &= ~(ENABLE_WINDOW_INPUT | ENABLE_MOUSE_INPUT);
    }
    SetConsoleMode(hIn, mode);
    #endif
}

InputHandler::InputHandler() {
    #ifdef _WIN32
    hConsole_ = GetStdHandle(STD_OUTPUT_HANDLE);
    hInput_ = GetStdHandle(STD_INPUT_HANDLE);
    GetConsoleMode(hInput_, &originalMode_);
    
    DWORD mode = originalMode_;
    mode &= ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT);
    mode |= ENABLE_WINDOW_INPUT | ENABLE_MOUSE_INPUT;
    SetConsoleMode(hInput_, mode);
    #endif
}

InputHandler::~InputHandler() {
    #ifdef _WIN32
    SetConsoleMode(hInput_, originalMode_);
    #endif
}

bool InputHandler::HasInput() const {
    #ifdef _WIN32
    DWORD count = 0;
    INPUT_RECORD record;
    PeekConsoleInput(hInput_, &record, 1, &count);
    return count > 0;
    #else
    return false;
    #endif
}

InputEvent InputHandler::Poll() {
    InputEvent event;
    event.type = InputEvent::None;
    
    #ifdef _WIN32
    INPUT_RECORD record;
    DWORD read = 0;
    
    if (!ReadConsoleInput(hInput_, &record, 1, &read) || read == 0) {
        return event;
    }
    
    if (record.EventType == KEY_EVENT && record.Event.KeyEvent.bKeyDown) {
        event.type = InputEvent::Key;
        event.key.keycode = record.Event.KeyEvent.wVirtualKeyCode;
        event.key.pressed = record.Event.KeyEvent.bKeyDown;
        event.key.ctrl = (record.Event.KeyEvent.dwControlKeyState & LEFT_CTRL_PRESSED) != 0;
        event.key.shift = (record.Event.KeyEvent.dwControlKeyState & SHIFT_PRESSED) != 0;
    } else if (record.EventType == MOUSE_EVENT) {
        event.type = InputEvent::Mouse;
        event.mouse.x = record.Event.MouseEvent.dwMousePosition.X;
        event.mouse.y = record.Event.MouseEvent.dwMousePosition.Y;
        
        if (record.Event.MouseEvent.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED) {
            event.mouse.button = 1;
            event.mouse.pressed = true;
        } else if (record.Event.MouseEvent.dwButtonState & RIGHTMOST_BUTTON_PRESSED) {
            event.mouse.button = 2;
            event.mouse.pressed = true;
        } else if (record.Event.MouseEvent.dwButtonState & FROM_LEFT_2ND_BUTTON_PRESSED) {
            event.mouse.button = 3;
            event.mouse.pressed = true;
        } else {
            event.mouse.button = 0;
            event.mouse.pressed = false;
        }
    } else if (record.EventType == WINDOW_BUFFER_SIZE_EVENT) {
        event.type = InputEvent::Resize;
    }
    #endif
    
    return event;
}

Pulse::Pulse(float frequency, float amplitude, float offset)
    : startTime_(std::chrono::steady_clock::now()), 
      frequency_(frequency), 
      amplitude_(amplitude), 
      offset_(offset) {}

float Pulse::Update() {
    auto now = std::chrono::steady_clock::now();
    float elapsed = std::chrono::duration<float>(now - startTime_).count();
    
    float phase = elapsed * frequency_ * 2.0f * 3.14159265f;
    float sine = std::sin(phase);
    
    return offset_ + amplitude_ * sine;
}

Color Pulse::ColorPulse(Color c1, Color c2) {
    float t = (Update() + 1.0f) * 0.5f;
    t = std::clamp(t, 0.0f, 1.0f);
    
    return Color(
        static_cast<uint8_t>(c1.r + (c2.r - c1.r) * t),
        static_cast<uint8_t>(c1.g + (c2.g - c1.g) * t),
        static_cast<uint8_t>(c1.b + (c2.b - c1.b) * t)
    );
}

Window::Window(std::string_view title, int x, int y, int w, int h)
    : title_(title), x_(x), y_(y), w_(w), h_(h),
      borderColor_(Color::NeonBlue()),
      titleColor_(Color::NeonGreen()) {}

void Window::Render(Renderer& renderer) {
    Color darkFill = Color::Darker();
    Color border = borderColor_;
    Color title = titleColor_;
    
    renderer.SetColor(border, darkFill);
    
    renderer.SetCursor(x_, y_);
    renderer.DrawChar('+');
    for (int i = 1; i < w_ - 1; ++i) renderer.DrawChar('-');
    renderer.DrawChar('+');
    
    for (int j = 1; j < h_ - 1; ++j) {
        renderer.SetCursor(x_, y_ + j);
        renderer.DrawChar('|');
        renderer.SetCursor(x_ + w_ - 1, y_ + j);
        renderer.DrawChar('|');
    }
    
    renderer.SetCursor(x_, y_ + h_ - 1);
    renderer.DrawChar('+');
    for (int i = 1; i < w_ - 1; ++i) renderer.DrawChar('-');
    renderer.DrawChar('+');
    
    if (!title_.empty() && w_ > static_cast<int>(title_.size()) + 4) {
        renderer.SetCursor(x_ + 2, y_);
        renderer.SetColor(title, darkFill);
        renderer.DrawText(" ");
        renderer.DrawText(title_);
        renderer.DrawText(" ");
    }
    
    renderer.FillRect(x_ + 1, y_ + 1, w_ - 2, h_ - 2, Color::White(), Color::Darker());
}

void Window::SetPosition(int x, int y) {
    x_ = x;
    y_ = y;
}

void Window::SetSize(int w, int h) {
    w_ = w;
    h_ = h;
}

Gauge::Gauge(float value, float max, std::string_view label)
    : value_(value), max_(max), label_(label), color_(Color::NeonGreen()) {}

void Gauge::Render(Renderer& renderer, int x, int y, int width) {
    if (width < 2) return;
    
    Color bg = Color::Dark();
    Color fill = color_;
    Color text = Color::White();
    
    int barWidth = width - 2;
    float fillRatio = std::clamp(value_ / max_, 0.0f, 1.0f);
    int filledWidth = static_cast<int>(barWidth * fillRatio);
    
    renderer.SetCursor(x, y);
    renderer.SetColor(text, bg);
    renderer.DrawChar('[');
    
    for (int i = 0; i < barWidth; ++i) {
        renderer.SetColor(i < filledWidth ? fill : Color::Darker(), bg);
        renderer.DrawChar(i < filledWidth ? '#' : '-');
    }
    
    renderer.SetColor(text, bg);
    renderer.DrawChar(']');
    
    if (!label_.empty() && width > static_cast<int>(label_.size()) + 8) {
        renderer.SetCursor(x, y + 1);
        renderer.SetColor(text, bg);
        renderer.DrawText(label_);
    }
}

GradientText::GradientText(std::string_view text)
    : text_(text) {}

void GradientText::Render(Renderer& renderer, int x, int y, Color start, Color end) {
    if (text_.empty()) return;
    
    renderer.SetCursor(x, y);
    float len = static_cast<float>(text_.size());
    
    for (size_t i = 0; i < text_.size(); ++i) {
        float t = static_cast<float>(i) / (std::max)(len - 1.0f, 1.0f);
        Color c = InterpolateColor(start, end, t);
        renderer.SetColor(c, Color::Darker());
        renderer.DrawChar(text_[i]);
    }
}

Color GradientText::InterpolateColor(Color c1, Color c2, float t) const {
    t = std::clamp(t, 0.0f, 1.0f);
    return Color(
        static_cast<uint8_t>(c1.r + (c2.r - c1.r) * t),
        static_cast<uint8_t>(c1.g + (c2.g - c1.g) * t),
        static_cast<uint8_t>(c1.b + (c2.b - c1.b) * t)
    );
}

Dashboard::Dashboard(int width, int height)
    : width_(width), height_(height),
      cpuUsage_(0.5f), memoryUsage_(0.6f), networkUsage_(0.3f),
      pulse_(2.0f, 0.5f, 0.5f),
      cpuGauge_(50.0f, 100.0f, "CPU"),
      memoryGauge_(60.0f, 100.0f, "MEM"),
      networkGauge_(30.0f, 100.0f, "NET"),
      title_("NEON TUI MONITOR v1.0") {
    
    windows_.emplace_back("SYSTEM STATUS", 1, 1, width - 2, 12);
    windows_.emplace_back("NETWORK TRAFFIC", 1, 13, width - 2, 6);
    windows_.emplace_back("PROCESS LIST", 1, 20, width - 2, height - 21);
}

void Dashboard::Update(float deltaTime) {
    UpdateSimulatedStats(deltaTime);
    
    cpuGauge_.SetValue(cpuUsage_ * 100.0f);
    memoryGauge_.SetValue(memoryUsage_ * 100.0f);
    networkGauge_.SetValue(networkUsage_ * 100.0f);
    
    float pulseVal = pulse_.Update();
    Color pulseColor = Color(
        static_cast<uint8_t>(0 + 255 * pulseVal),
        static_cast<uint8_t>(255 * (1.0f - pulseVal)),
        static_cast<uint8_t>(255)
    );
    cpuGauge_.SetColor(pulseColor);
}

void Dashboard::Render(Renderer& renderer) {
    renderer.Clear();
    
    for (auto& window : windows_) {
        window.Render(renderer);
    }
    
    cpuGauge_.Render(renderer, 5, 4, 20);
    memoryGauge_.Render(renderer, 5, 7, 20);
    networkGauge_.Render(renderer, 5, 10, 20);
    
    Color titleStart = Color::NeonBlue();
    Color titleEnd = Color::NeonPink();
    title_.Render(renderer, width_ / 2 - 10, 0, titleStart, titleEnd);
    
    renderer.SetCursor(30, 5);
    renderer.SetColor(Color::White(), Color::Darker());
    renderer.DrawText("UPTIME: ");
    renderer.SetColor(Color::NeonGreen(), Color::Darker());
    renderer.DrawText("12:34:56");
    
    renderer.SetCursor(30, 7);
    renderer.SetColor(Color::White(), Color::Darker());
    renderer.DrawText("LOAD: ");
    renderer.SetColor(Color::NeonOrange(), Color::Darker());
    renderer.DrawText("1.23 0.89 0.67");
    
    renderer.SetCursor(30, 9);
    renderer.SetColor(Color::White(), Color::Darker());
    renderer.DrawText("TEMP: ");
    renderer.SetColor(Color::NeonPurple(), Color::Darker());
    renderer.DrawText("65 C / 72 C");
    
    renderer.SetCursor(3, 14);
    renderer.SetColor(Color::NeonBlue(), Color::Darker());
    renderer.DrawText("v IN:  1.2 MB/s");
    
    renderer.SetCursor(3, 16);
    renderer.SetColor(Color::NeonPink(), Color::Darker());
    renderer.DrawText("^ OUT: 847 KB/s");
    
    renderer.SetCursor(3, 21);
    renderer.SetColor(Color::NeonGreen(), Color::Darker());
    renderer.DrawText("[PID]   [PROCESS]        [CPU]   [MEM]");
    
    const char* processes[][4] = {
        {"1234", "neon_renderer.exe", "12.3", "256M"},
        {"5678", "cyberpunk_daemon",  "8.7",  "128M"},
        {"9012", "quantum_worker",    "5.2",  "64M"},
        {"3456", "neural_network.py", "3.1",  "512M"},
        {"7890", "matrix_shader",     "1.8",  "32M"}
    };
    
    for (int i = 0; i < 5; ++i) {
        renderer.SetCursor(3, 22 + i);
        renderer.SetColor(Color::White(), Color::Darker());
        renderer.DrawText(processes[i][0]);
        renderer.SetCursor(12, 22 + i);
        renderer.DrawText(processes[i][1]);
        renderer.SetCursor(32, 22 + i);
        renderer.SetColor(Color::NeonOrange(), Color::Darker());
        renderer.DrawText(processes[i][2]);
        renderer.DrawText("%");
        renderer.SetCursor(40, 22 + i);
        renderer.SetColor(Color::NeonPurple(), Color::Darker());
        renderer.DrawText(processes[i][3]);
    }
}

bool Dashboard::HandleInput(const InputEvent& event) {
    if (event.type == InputEvent::Key) {
        if (event.key.keycode == 27) {
            return false;
        }
    }
    return true;
}

void Dashboard::UpdateSimulatedStats(float deltaTime) {
    static float time = 0.0f;
    time += deltaTime;
    
    cpuUsage_ = 0.4f + 0.3f * std::sin(time * 0.5f) + 0.1f * std::sin(time * 1.7f);
    memoryUsage_ = 0.5f + 0.2f * std::sin(time * 0.3f);
    networkUsage_ = 0.2f + 0.15f * std::sin(time * 0.8f) + 0.1f * std::sin(time * 2.3f);
    
    cpuUsage_ = std::clamp(cpuUsage_, 0.1f, 0.95f);
    memoryUsage_ = std::clamp(memoryUsage_, 0.3f, 0.9f);
    networkUsage_ = std::clamp(networkUsage_, 0.05f, 0.8f);
}

class ThinkingPanel {
public:
    ThinkingPanel(int x, int y, int w, int h);
    
    void SetThinkingText(std::string_view text) { thinkingText_ = text; }
    void AddToken(std::string_view token) { thinkingText_ += token; }
    void Clear() { thinkingText_.clear(); }
    
    void Render(Renderer& renderer);
    
private:
    int x_, y_, w_, h_;
    std::string thinkingText_;
    size_t scrollOffset_;
};

class CodeDiffPanel {
public:
    CodeDiffPanel(int x, int y, int w, int h);
    
    struct DiffLine {
        enum Type { Add, Remove, Neutral };
        Type type;
        std::string content;
    };
    
    void SetDiffs(const std::vector<DiffLine>& diffs) { diffs_ = diffs; }
    void AddDiff(const DiffLine& diff) { diffs_.push_back(diff); }
    void Clear() { diffs_.clear(); }
    
    void Render(Renderer& renderer);
    
private:
    int x_, y_, w_, h_;
    std::vector<DiffLine> diffs_;
    size_t scrollOffset_;
};

class StatusBar {
public:
    StatusBar(int y, int width);
    
    void SetTokenCount(int used, int max) { tokensUsed_ = used; tokensMax_ = max; }
    void SetStatus(std::string_view status) { status_ = status; }
    void SetPlanActive(bool active) { planActive_ = active; }
    
    void Render(Renderer& renderer);
    
private:
    int y_, width_;
    int tokensUsed_;
    int tokensMax_;
    std::string status_;
    bool planActive_;
};

class ZaiDashboard {
public:
    ZaiDashboard(int width, int height);
    
    void Update(float deltaTime);
    void Render(Renderer& renderer);
    bool HandleInput(const InputEvent& event);
    
    ThinkingPanel& GetThinkingPanel() { return thinkingPanel_; }
    CodeDiffPanel& GetCodeDiffPanel() { return codeDiffPanel_; }
    StatusBar& GetStatusBar() { return statusBar_; }
    
private:
    int width_, height_;
    ThinkingPanel thinkingPanel_;
    CodeDiffPanel codeDiffPanel_;
    StatusBar statusBar_;
    
    void SimulateZaiActivity(float deltaTime);
};

int main() {
    Renderer::EnableANSI();
    Renderer::HideCursor();
    Renderer::SetRawMode(true);
    
    int width = 80;
    int height = 30;
    
    Renderer renderer(width, height);
    Dashboard dashboard(width, height);
    InputHandler input;
    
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
            InputEvent event = input.Poll();
            if (!dashboard.HandleInput(event)) {
                running = false;
            }
        }
        
        dashboard.Update(deltaTime);
        dashboard.Render(renderer);
        renderer.Present();
        
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
    
    Renderer::ShowCursor();
    Renderer::SetRawMode(false);
    
    return 0;
}

ThinkingPanel::ThinkingPanel(int x, int y, int w, int h)
    : x_(x), y_(y), w_(w), h_(h), scrollOffset_(0) {}

void ThinkingPanel::Render(Renderer& renderer) {
    renderer.SetColor(Color::NeonPurple(), Color::Darker());
    
    renderer.SetCursor(x_, y_);
    renderer.DrawChar('+');
    for (int i = 1; i < w_ - 1; ++i) renderer.DrawChar('-');
    renderer.DrawChar('+');
    
    for (int j = 1; j < h_; ++j) {
        renderer.SetCursor(x_, y_ + j);
        renderer.DrawChar('|');
        renderer.SetCursor(x_ + w_ - 1, y_ + j);
        renderer.DrawChar('|');
    }
    
    renderer.SetCursor(x_, y_ + h_);
    renderer.DrawChar('+');
    for (int i = 1; i < w_ - 1; ++i) renderer.DrawChar('-');
    renderer.DrawChar('+');
    
    renderer.SetCursor(x_ + 2, y_);
    renderer.SetColor(Color::White(), Color::Darker());
    renderer.DrawText(" AI THINKING ");
    
    renderer.SetCursor(x_ + 1, y_ + 1);
    renderer.SetColor(Color::NeonPurple(), Color::Darker());
    
    size_t pos = 0;
    int line = 0;
    int availableLines = h_ - 2;
    
    for (size_t i = 0; i < thinkingText_.size() && line < availableLines; ++i) {
        if (thinkingText_[i] == '\n') {
            line++;
            pos = 0;
            if (line >= availableLines) break;
            renderer.SetCursor(x_ + 1, y_ + 1 + line);
        } else if (pos < static_cast<size_t>(w_ - 2)) {
            renderer.DrawChar(thinkingText_[i]);
            pos++;
        }
    }
}

CodeDiffPanel::CodeDiffPanel(int x, int y, int w, int h)
    : x_(x), y_(y), w_(w), h_(h), scrollOffset_(0) {}

void CodeDiffPanel::Render(Renderer& renderer) {
    renderer.SetColor(Color::NeonBlue(), Color::Darker());
    
    renderer.SetCursor(x_, y_);
    renderer.DrawChar('+');
    for (int i = 1; i < w_ - 1; ++i) renderer.DrawChar('-');
    renderer.DrawChar('+');
    
    for (int j = 1; j < h_; ++j) {
        renderer.SetCursor(x_, y_ + j);
        renderer.DrawChar('|');
        renderer.SetCursor(x_ + w_ - 1, y_ + j);
        renderer.DrawChar('|');
    }
    
    renderer.SetCursor(x_, y_ + h_);
    renderer.DrawChar('+');
    for (int i = 1; i < w_ - 1; ++i) renderer.DrawChar('-');
    renderer.DrawChar('+');
    
    renderer.SetCursor(x_ + 2, y_);
    renderer.SetColor(Color::White(), Color::Darker());
    renderer.DrawText(" CODE DIFF ");
    
    renderer.SetCursor(x_ + 1, y_ + 1);
    
    int availableLines = h_ - 2;
    int startLine = static_cast<int>(scrollOffset_);
    
    for (int i = 0; i < availableLines && (startLine + i) < static_cast<int>(diffs_.size()); ++i) {
        const DiffLine& diff = diffs_[startLine + i];
        
        renderer.SetCursor(x_ + 1, y_ + 1 + i);
        
        if (diff.type == DiffLine::Add) {
            renderer.SetColor(Color::NeonGreen(), Color::Darker());
            renderer.DrawChar('+');
        } else if (diff.type == DiffLine::Remove) {
            renderer.SetColor(Color::NeonPink(), Color::Darker());
            renderer.DrawChar('-');
        } else {
            renderer.SetColor(Color::White(), Color::Darker());
            renderer.DrawChar(' ');
        }
        
        renderer.SetColor(diff.type == DiffLine::Add ? Color::NeonGreen() : 
                      diff.type == DiffLine::Remove ? Color::NeonPink() : 
                      Color::White(), Color::Darker());
        
        size_t maxChars = static_cast<size_t>(w_ - 4);
        size_t len = (std::min)(diff.content.size(), maxChars);
        for (size_t j = 0; j < len; ++j) {
            renderer.DrawChar(diff.content[j]);
        }
    }
}

StatusBar::StatusBar(int y, int width)
    : y_(y), width_(width), tokensUsed_(0), tokensMax_(200000), 
      status_("Ready"), planActive_(false) {}

void StatusBar::Render(Renderer& renderer) {
    renderer.SetCursor(0, y_);
    renderer.SetColor(Color::Dark(), Color::Dark());
    
    for (int i = 0; i < width_; ++i) {
        renderer.DrawChar(' ');
    }
    
    renderer.SetCursor(2, y_);
    renderer.SetColor(planActive_ ? Color::NeonGreen() : Color::White(), Color::Dark());
    renderer.DrawText("Z.ai Plan: ");
    renderer.DrawText(planActive_ ? "ACTIVE" : "IDLE");
    
    renderer.SetCursor(width_ - 25, y_);
    renderer.SetColor(Color::NeonBlue(), Color::Dark());
    renderer.DrawText("Tokens: ");
    
    char tokenStr[32];
    snprintf(tokenStr, sizeof(tokenStr), "%d/%d", tokensUsed_, tokensMax_);
    renderer.SetColor(tokensUsed_ > tokensMax_ ? Color::NeonPink() : Color::White(), Color::Dark());
    renderer.DrawText(tokenStr);
    
    renderer.SetCursor(width_ / 2 - 10, y_);
    renderer.SetColor(Color::NeonPurple(), Color::Dark());
    renderer.DrawText("Status: ");
    renderer.SetColor(Color::White(), Color::Dark());
    renderer.DrawText(status_);
}

ZaiDashboard::ZaiDashboard(int width, int height)
    : width_(width), height_(height),
      thinkingPanel_(1, 1, 35, height - 4),
      codeDiffPanel_(37, 1, width - 38, height - 4),
      statusBar_(height - 2, width) {}

void ZaiDashboard::Update(float deltaTime) {
    SimulateZaiActivity(deltaTime);
}

void ZaiDashboard::Render(Renderer& renderer) {
    renderer.Clear();
    
    thinkingPanel_.Render(renderer);
    codeDiffPanel_.Render(renderer);
    statusBar_.Render(renderer);
}

bool ZaiDashboard::HandleInput(const InputEvent& event) {
    if (event.type == InputEvent::Key) {
        if (event.key.keycode == 27) {
            return false;
        }
    }
    return true;
}

void ZaiDashboard::SimulateZaiActivity(float deltaTime) {
    static float timer = 0.0f;
    timer += deltaTime;
    
    if (timer > 0.5f) {
        timer = 0.0f;
        
        static int step = 0;
        step++;
        
        if (step == 1) {
            thinkingPanel_.AddToken("Analyzing codebase structure...\n");
            statusBar_.SetStatus("Scanning");
        } else if (step == 2) {
            thinkingPanel_.AddToken("Identifying optimization targets...\n");
            statusBar_.SetStatus("Processing");
        } else if (step == 3) {
            thinkingPanel_.AddToken("Generating improvements...\n");
            statusBar_.SetStatus("Generating");
            statusBar_.SetPlanActive(true);
            
            codeDiffPanel_.Clear();
            codeDiffPanel_.AddDiff({CodeDiffPanel::DiffLine::Add, "void OptimizedFunction() {"});
            codeDiffPanel_.AddDiff({CodeDiffPanel::DiffLine::Add, "    // Fast SIMD implementation"});
            codeDiffPanel_.AddDiff({CodeDiffPanel::DiffLine::Add, "    __m128 a = _mm_load_ps(data);"});
        } else if (step == 4) {
            codeDiffPanel_.AddDiff({CodeDiffPanel::DiffLine::Remove, "void SlowFunction() {"});
            codeDiffPanel_.AddDiff({CodeDiffPanel::DiffLine::Remove, "    for (int i = 0; i < n; i++) {"});
            codeDiffPanel_.AddDiff({CodeDiffPanel::DiffLine::Remove, "        result += data[i];");
            codeDiffPanel_.AddDiff({CodeDiffPanel::DiffLine::Remove, "    }"});
            thinkingPanel_.AddToken("Diff generated successfully!\n");
            statusBar_.SetStatus("Complete");
        } else if (step > 6) {
            step = 0;
            thinkingPanel_.Clear();
            codeDiffPanel_.Clear();
            statusBar_.SetStatus("Ready");
            statusBar_.SetPlanActive(false);
        }
        
        statusBar_.SetTokenCount(142000 + step * 10000, 200000);
    }
}

#endif // NEONUI_IMPLEMENTATION
}
