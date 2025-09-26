#ifndef D3D11_TUTORIAL_TIMER_H
#define D3D11_TUTORIAL_TIMER_H

#include <chrono>

class Timer {
public:
    Timer();

    double GetMilisecondsElapsed();

    void Restart();

    bool Stop();

    bool Start();

private:
    bool isrunning = false;

    std::chrono::time_point<std::chrono::steady_clock> start;
    std::chrono::time_point<std::chrono::steady_clock> stop;

};

#endif //D3D11_TUTORIAL_TIMER_H
