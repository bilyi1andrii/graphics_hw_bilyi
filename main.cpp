#include "Engine.h"


int APIENTRY wWinMain(HINSTANCE hIstance,
                      HINSTANCE hPrevInstace,
                      LPWSTR lpCmdLine,
                      int nCmdShow) {
    HRESULT hr = CoInitialize(NULL);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to call CoInitialize.");
        return -1;
    }

    Engine engine;
    if (engine.Initialize(hIstance, "Title", "MyWindowClass", 800, 600)) {
        while (engine.ProcessMessages() == true) {
            engine.frameTimer.Restart();
            engine.Update();
            engine.RenderFrame();
            double ms = engine.frameTimer.GetMilisecondsElapsed();
        }
    }

    return 0;
}
