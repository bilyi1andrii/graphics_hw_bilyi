#ifndef D3D11_TUTORIAL_ENGINE_H
#define D3D11_TUTORIAL_ENGINE_H
#include "Timer.h"
#include "RenderWindow.h"
#include "KeyboardClass.h"
#include "MouseClass.h"
#include "Graphics.h"

class Engine {
public:
    bool Initialize(HINSTANCE hInstance, std::string window_title, std::string window_class, int width, int height);

    bool ProcessMessages();

    void Update();

    void RenderFrame();

    Engine();

    LRESULT WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    Timer frameTimer;
    bool vsync = false; // choose one and KEEP IT THE SAME for both tests
    // logging
    std::vector<double> frameTimesMsInst; // samples when instanced
    std::vector<double> frameTimesMsNoInst;
    RenderMode renderMode = RenderMode::NonInstanced;

    void ToggleMode() {
        renderMode = (renderMode == RenderMode::Instanced)
                         ? RenderMode::NonInstanced
                         : RenderMode::Instanced;
    }

private:
    Timer timer;
    RenderWindow render_window;
    KeyboardClass keyboard;
    MouseClass mouse;
    Graphics gfx;
};

#endif //D3D11_TUTORIAL_ENGINE_H
