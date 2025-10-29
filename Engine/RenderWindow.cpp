#include "Engine.h"

#include <utility>

bool RenderWindow::Initialize(Engine *pWindowContainer, HINSTANCE shInstance, std::string swindow_title,
                              std::string swindow_class, int swidth, int sheight) {
    hInstance = shInstance;
    width = swidth;
    height = sheight;
    window_title = std::move(swindow_title);
    window_title_wide = StringConverter::StringToWide(window_title);
    window_class = std::move(swindow_class);
    window_class_wide = StringConverter::StringToWide(window_class);
    //wide string representation of class string (used for registering class and creating window)

    RegisterWindowClass();

    int centerScreenX = GetSystemMetrics(SM_CXSCREEN) / 2 - width / 2;
    int centerScreenY = GetSystemMetrics(SM_CYSCREEN) / 2 - height / 2;

    RECT wr;
    wr.left = centerScreenX;
    wr.top = centerScreenY;
    wr.right = wr.left + width;
    wr.bottom = wr.top + height;
    AdjustWindowRect(&wr, WS_CAPTION | WS_OVERLAPPEDWINDOW | WS_SYSMENU, FALSE);


    handle = CreateWindowEx(
        0,
        window_class_wide.c_str(),
        window_title_wide.c_str(),
        WS_CAPTION | WS_OVERLAPPEDWINDOW | WS_SYSMENU,
        wr.left, //Window X Position
        wr.top, //Window Y Position
        wr.right - wr.left, //Window Width
        wr.bottom - wr.top, //Window Height
        NULL, //Handle to parent of this window.
        NULL,
        hInstance,
        pWindowContainer);

    if (handle == NULL) {
        ErrorLogger::Log(GetLastError(), "CreateWindowEX Failed for window: " + window_title);
        return false;
    }

    // Bring the window up on the screen and set it as main focus.
    ShowWindow(handle, SW_SHOW);
    SetForegroundWindow(handle);
    SetFocus(handle);

    return true;
}

bool RenderWindow::ProcessMessages() {
    MSG msg;
    std::memset(&msg, 0, sizeof(MSG));

    while (PeekMessage(
        &msg,
        handle,
        0,
        0,
        PM_REMOVE))
    //Remove message after capturing it via PeekMessage.
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    if (msg.message == WM_NULL) {
        if (!IsWindow(handle)) {
            handle = NULL;
            UnregisterClass(window_class_wide.c_str(), hInstance);
            return false;
        }
    }

    return true;
}

HWND RenderWindow::GetHWND() const {
    return handle;
}

RenderWindow::~RenderWindow() {
    if (handle != NULL) {
        UnregisterClass(window_class_wide.c_str(), hInstance);
        DestroyWindow(handle);
    }
}

LRESULT CALLBACK HandleMsgRedirect(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == WM_CLOSE) {
        DestroyWindow(hwnd);
        return 0;
    }
    auto *const pWindow = reinterpret_cast<Engine *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    // forward message to window class handler
    return pWindow->WindowProc(hwnd, uMsg, wParam, lParam);
}

LRESULT CALLBACK HandleMessageSetup(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == WM_NCCREATE) {
        const CREATESTRUCTW *const pCreate = reinterpret_cast<CREATESTRUCTW *>(lParam);
        auto *pWindow = reinterpret_cast<Engine *>(pCreate->lpCreateParams);
        if (pWindow == nullptr) {
            ErrorLogger::Log("Critical Error: Pointer to window container is null during WM_NCCREATE.");
            exit(-1);
        }
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pWindow));
        SetWindowLongPtr(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(HandleMsgRedirect));
        return pWindow->WindowProc(hwnd, uMsg, wParam, lParam);
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}


void RenderWindow::RegisterWindowClass() const {
    WNDCLASSEX wc;
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = HandleMessageSetup; //Pointer to Window Proc function for handling messages from this window
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = NULL;
    wc.hIconSm = NULL;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszMenuName = NULL;
    wc.lpszClassName = window_class_wide.c_str();
    wc.cbSize = sizeof(WNDCLASSEX);
    RegisterClassEx(&wc); // Register the class so that it is usable.
}
