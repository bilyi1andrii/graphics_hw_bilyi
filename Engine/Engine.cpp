#include "Engine.h"
#include "ErrorLogger.h"
#include <memory>
#include <utility>

Engine::Engine() {
    static bool raw_input_initialized = false;
    if (raw_input_initialized == false) {
        RAWINPUTDEVICE rid;

        rid.usUsagePage = 0x01; //Mouse
        rid.usUsage = 0x02;
        rid.dwFlags = 0;
        rid.hwndTarget = NULL;

        if (RegisterRawInputDevices(&rid, 1, sizeof(rid)) == FALSE) {
            ErrorLogger::Log(GetLastError(), "Failed to register raw input devices.");
            exit(-1);
        }

        raw_input_initialized = true;
    }
}

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT Engine::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam))
        return true;

    switch (uMsg) {
        //Keyboard Messages
        case WM_KEYDOWN: {
            UINT vk = static_cast<UINT>(wParam);
            const UINT sc = (lParam >> 16) & 0xFF; // scan code
            const bool wasPressed = (lParam & 0x40000000) != 0;

            if (vk == VK_SHIFT) {
                const UINT lsc = MapVirtualKey(VK_LSHIFT, MAPVK_VK_TO_VSC);
                const UINT rsc = MapVirtualKey(VK_RSHIFT, MAPVK_VK_TO_VSC);
                if (sc == lsc) vk = VK_LSHIFT;
                else if (sc == rsc) vk = VK_RSHIFT;
            }

            if (keyboard.IsKeysAutoRepeat() || !wasPressed) {
                keyboard.OnKeyPressed(static_cast<unsigned char>(vk));
            }
            return 0;
        }

        case WM_KEYUP: {
            UINT vk = static_cast<UINT>(wParam);
            const UINT sc = (lParam >> 16) & 0xFF;

            if (vk == VK_SHIFT) {
                const UINT lsc = MapVirtualKey(VK_LSHIFT, MAPVK_VK_TO_VSC);
                const UINT rsc = MapVirtualKey(VK_RSHIFT, MAPVK_VK_TO_VSC);
                if (sc == lsc) vk = VK_LSHIFT;
                else if (sc == rsc) vk = VK_RSHIFT;
            }

            keyboard.OnKeyReleased(static_cast<unsigned char>(vk));
            return 0;
        }

        case WM_CHAR: {
            auto ch = static_cast<unsigned char>(wParam);
            if (keyboard.IsCharsAutoRepeat()) {
                keyboard.OnChar(ch);
            } else {
                const bool wasPressed = lParam & 0x40000000;
                if (!wasPressed) {
                    keyboard.OnChar(ch);
                }
            }
            return 0;
        }
        //Mouse Messages
        case WM_MOUSEMOVE: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            mouse.OnMouseMove(x, y);
            return 0;
        }
        case WM_LBUTTONDOWN: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            mouse.OnLeftPressed(x, y);
            return 0;
        }
        case WM_RBUTTONDOWN: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            mouse.OnRightPressed(x, y);
            return 0;
        }
        case WM_MBUTTONDOWN: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            mouse.OnMiddlePressed(x, y);
            return 0;
        }
        case WM_LBUTTONUP: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            mouse.OnLeftReleased(x, y);
            return 0;
        }
        case WM_RBUTTONUP: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            mouse.OnRightReleased(x, y);
            return 0;
        }
        case WM_MBUTTONUP: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            mouse.OnMiddleReleased(x, y);
            return 0;
        }
        case WM_MOUSEWHEEL: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            if (GET_WHEEL_DELTA_WPARAM(wParam) > 0) {
                mouse.OnWheelUp(x, y);
            } else if (GET_WHEEL_DELTA_WPARAM(wParam) < 0) {
                mouse.OnWheelDown(x, y);
            }
            return 0;
        }
        case WM_INPUT: {
            UINT dataSize;
            GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, NULL, &dataSize, sizeof(RAWINPUTHEADER));

            if (dataSize > 0) {
                std::unique_ptr<BYTE[]> rawdata = std::make_unique<BYTE[]>(dataSize);
                if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, rawdata.get(), &dataSize,
                                    sizeof(RAWINPUTHEADER)) == dataSize) {
                    auto *raw = reinterpret_cast<RAWINPUT *>(rawdata.get());
                    if (raw->header.dwType == RIM_TYPEMOUSE) {
                        mouse.OnMouseMoveRaw(raw->data.mouse.lLastX, raw->data.mouse.lLastY);
                    }
                }
            }

            return DefWindowProc(hwnd, uMsg, wParam, lParam); //Need to call DefWindowProc for WM_INPUT messages
        }
        default:
            return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
}


bool Engine::Initialize(HINSTANCE hInstance, std::string in_window_title, std::string in_window_class, int width,
                        int height, const std::optional<BenchScene> &bench) {
    timer.Start();

    if (!render_window.Initialize(this, hInstance, std::move(in_window_title), std::move(in_window_class), width,
                                  height)) {
        return false;
    }
    if (!gfx.Initialize(render_window.GetHWND(), width, height, bench)) {
        return false;
    }
    return true;
}

bool Engine::ProcessMessages() {
    return render_window.ProcessMessages();
}

void Engine::Update() {
    float dt = timer.GetMilisecondsElapsed();
    timer.Restart();
    while (!keyboard.CharBufferIsEmpty()) {
        unsigned char ch = keyboard.ReadChar();
    }

    while (!keyboard.KeyBufferIsEmpty()) {
        KeyboardEvent kbe = keyboard.ReadKey();
        unsigned char keycode = kbe.GetKeyCode();
    }

    while (!mouse.EventBufferIsEmpty()) {
        MouseEvent me = mouse.ReadEvent();
        if (mouse.IsRightDown()) {
            if (me.GetType() == MouseEvent::EventType::RAW_MOVE) {
                gfx.camera.AdjustRotation((float) me.GetPosY() * 0.01f, (float) me.GetPosX() * 0.01f, 0);
            }
        }
    }


    const float cameraSpeed = 0.0125f * dt;

    // gfx.girlie.AdjustRotation(0.0f, 0.0001f * dt, 0.0f);

    if (keyboard.KeyIsPressed('W')) {
        gfx.camera.AdjustPosition(DX::XMVectorScale(gfx.camera.GetForwardVector(), cameraSpeed));
    }
    if (keyboard.KeyIsPressed('S')) {
        gfx.camera.AdjustPosition(DX::XMVectorScale(gfx.camera.GetBackwardVector(), cameraSpeed));
    }
    if (keyboard.KeyIsPressed('A')) {
        gfx.camera.AdjustPosition(DX::XMVectorScale(gfx.camera.GetLeftVector(), cameraSpeed));
    }
    if (keyboard.KeyIsPressed('D')) {
        gfx.camera.AdjustPosition(DX::XMVectorScale(gfx.camera.GetRightVector(), cameraSpeed));
    }
    if (keyboard.KeyIsPressed(VK_SPACE)) {
        gfx.camera.AdjustPosition(0.0f, cameraSpeed, 0.0f);
    }
    if (keyboard.KeyIsPressed(VK_LSHIFT)) {
        gfx.camera.AdjustPosition(0.0f, -cameraSpeed, 0.0f);
    }

    if (keyboard.KeyIsPressed('C')) {
        DX::XMVECTOR lightPosition = gfx.camera.GetPositionVector();
        lightPosition = DX::XMVectorAdd(gfx.camera.GetForwardVector(), lightPosition);
        gfx.lights.spots[gfx.spotLight].
                SetPosition(DX::XMVectorSubtract(lightPosition, DX::XMVECTOR{0.0f, 0.5f, 0.0f}));

        DirectX::XMVECTOR f = DirectX::XMVector3Normalize(gfx.camera.GetForwardVector());

        DX::XMFLOAT3 f3 = MotionObj::ConvertToFloat3(f);
        gfx.lights.spots[gfx.spotLight].direction = f3;


        float yaw = std::atan2(f3.x, f3.z);

        float pitch = -std::asin(f3.y);

        float roll = 0.0f;

        pitch += DX::XM_PIDIV2;
        gfx.lights.spots[gfx.spotLight].SetRotation(pitch, yaw, roll);
    }


    static bool prevI = false;
    bool curI = keyboard.KeyIsPressed('I');

    if (curI && !prevI) {
        renderMode = (renderMode == RenderMode::Instanced)
                         ? RenderMode::NonInstanced
                         : RenderMode::Instanced;

        const char *name = (renderMode == RenderMode::Instanced) ? "Instanced" : "NonInstanced";
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Render Mode: %s", name);
        ErrorLogger::Log(buf);
    }
    prevI = curI;
}

void Engine::RenderFrame() {
    gfx.RenderFrame(renderMode);
}
