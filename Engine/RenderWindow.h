#ifndef D3D11_TUTORIAL_RENDERWINDOW_H
#define D3D11_TUTORIAL_RENDERWINDOW_H
#include "ErrorLogger.h"

class Engine;

class RenderWindow {
public:
    bool Initialize(Engine *pWindowContainer, HINSTANCE hInstance, std::string window_title,
                    std::string window_class, int width, int height);

    bool ProcessMessages();

    HWND GetHWND() const;

    ~RenderWindow();

private:
    void RegisterWindowClass() const;

    HWND handle = NULL; //Handle to this window
    HINSTANCE hInstance = NULL; //Handle to application instance
    std::string window_title;
    std::wstring window_title_wide;
    std::string window_class;
    std::wstring window_class_wide;
    int width = 0;
    int height = 0;
};
#endif //D3D11_TUTORIAL_RENDERWINDOW_H
