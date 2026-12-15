#include <filesystem>
#include <fstream>
#include "Engine.h"

// Assets and shaders are loaded with paths relative to the project root
// (Data/..., shaders_bin/...). The exe can live in cmake-build-*/ (Ninja) or
// build/Debug/ (Visual Studio generator) and can be started from any folder,
// so walk up from the exe's location and make the project root the working directory.
static void SetWorkingDirectoryToProjectRoot() {
    wchar_t exePath[MAX_PATH];
    if (GetModuleFileNameW(nullptr, exePath, MAX_PATH) == 0)
        return;

    std::error_code ec;
    for (std::filesystem::path dir = std::filesystem::path(exePath).parent_path();
         !dir.empty(); dir = dir.parent_path()) {
        if (std::filesystem::is_directory(dir / "Data", ec) &&
            std::filesystem::is_directory(dir / "shaders_bin", ec)) {
            std::filesystem::current_path(dir, ec);
            return;
        }
        if (dir == dir.root_path())
            break;
    }
}

void SaveCSV(const std::string &path,
             const std::vector<double> &data) {
    std::ofstream f(path);
    f << "frame,ms\n";
    for (size_t i = 0; i < data.size(); ++i)
        f << i << "," << data[i] << "\n";
}

int time_flag = false;

int APIENTRY wWinMain(HINSTANCE hIstance,
                      HINSTANCE hPrevInstace,
                      LPWSTR lpCmdLine,
                      int nCmdShow) {
    HRESULT hr = CoInitialize(NULL);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to call CoInitialize.");
        return -1;
    }

    SetWorkingDirectoryToProjectRoot();

    Engine engine;
    if (!engine.Initialize(hIstance, "Title", "MyWindowClass", 1280, 720))
        return 0;

    int phase = 0; // 0 = Instanced, 1 = NonInstanced, 2 = done
    int warmup = 60;
    int samples = 0;
    const int maxSamples = 500;

    engine.renderMode = RenderMode::Instanced;

    while (engine.ProcessMessages()) {
        engine.frameTimer.Restart();

        engine.Update();

        double start_ms = engine.frameTimer.GetMilisecondsElapsed();

        engine.RenderFrame();

        double end_ms = engine.frameTimer.GetMilisecondsElapsed();
        double ms = end_ms - start_ms;

        if (!time_flag)
            continue;

        if (warmup > 0) {
            --warmup;
        } else if (samples < maxSamples) {
            if (engine.renderMode == RenderMode::Instanced)
                engine.frameTimesMsInst.push_back(ms);
            else
                engine.frameTimesMsNoInst.push_back(ms);
            ++samples;
        } else {
            if (phase == 0) {
                engine.renderMode = RenderMode::NonInstanced;
                phase = 1;
                warmup = 60;
                samples = 0;
            } else {
                SaveCSV("instanced.csv", engine.frameTimesMsInst);
                SaveCSV("noninstanced.csv", engine.frameTimesMsNoInst);
                break;
            }
        }
    }

    return 0;
}
