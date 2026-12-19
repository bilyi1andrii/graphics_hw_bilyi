#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include "Engine.h"
#include <shellapi.h>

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

// bench modes: --model FILE --camera EX,EY,EZ,TX,TY,TZ [--fov DEG] [--sun DX,DY,DZ,S] (one model)
//              --model FILE --count N [--instanced 1|0] [--fov DEG] (a grid of N copies, unlit, no shadows)
// no arguments: the sandbox scene
static std::optional<BenchScene> ParseBenchScene(bool &valid) {
    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    BenchScene scene;
    bool hasCamera = false;
    valid = argc % 2 == 1;
    for (int i = 1; valid && i + 1 < argc; i += 2) {
        const std::wstring arg = argv[i];
        const std::wstring value = argv[i + 1];
        if (arg == L"--model") {
            scene.modelPath = std::filesystem::path(value).string();
        } else if (arg == L"--camera") {
            DX::XMFLOAT3 &e = scene.eye, &t = scene.target;
            hasCamera = swscanf_s(value.c_str(), L"%f,%f,%f,%f,%f,%f", &e.x, &e.y, &e.z, &t.x, &t.y, &t.z) == 6;
            valid = hasCamera;
        } else if (arg == L"--sun") {
            DX::XMFLOAT4 sun{};
            valid = swscanf_s(value.c_str(), L"%f,%f,%f,%f", &sun.x, &sun.y, &sun.z, &sun.w) == 4 && sun.w > 0.0f;
            scene.sun = sun;
        } else if (arg == L"--fov") {
            valid = swscanf_s(value.c_str(), L"%f", &scene.fovDegrees) == 1;
        } else if (arg == L"--count") {
            valid = swscanf_s(value.c_str(), L"%d", &scene.gridCount) == 1 && scene.gridCount > 0;
        } else if (arg == L"--instanced") {
            valid = value == L"1" || value == L"0";
            scene.instanced = value == L"1";
        } else {
            valid = false;
        }
    }
    LocalFree(argv);
    if (argc == 1)
        return std::nullopt;
    const bool grid = scene.gridCount > 0;
    valid = valid && !scene.modelPath.empty() && hasCamera != grid && !(grid && scene.sun);
    return valid ? std::optional(scene) : std::nullopt;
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

    bool validArgs = true;
    const std::optional<BenchScene> benchScene = ParseBenchScene(validArgs);
    if (!validArgs) {
        ErrorLogger::Log("Usage: --model FILE --camera EX,EY,EZ,TX,TY,TZ [--fov DEG] [--sun DX,DY,DZ,S]\n"
                         "       --model FILE --count N [--instanced 1|0] [--fov DEG]");
        return 2;
    }

    Engine engine;
    if (!engine.Initialize(hIstance, "Title", "MyWindowClass", 1280, 720, benchScene))
        return 0;

    int phase = 0; // 0 = Instanced, 1 = NonInstanced, 2 = done
    int warmup = 60;
    int samples = 0;
    const int maxSamples = 500;

    engine.renderMode = benchScene && !benchScene->instanced ? RenderMode::NonInstanced : RenderMode::Instanced;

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
