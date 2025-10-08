#ifndef D3D11_TUTORIAL_MOUSECLASS_H
#define D3D11_TUTORIAL_MOUSECLASS_H

#include "MouseEvent.h"
#include <queue>

class MouseClass {
public:
    void OnLeftPressed(int ix, int iy);

    void OnLeftReleased(int ix, int iy);

    void OnRightPressed(int ix, int iy);

    void OnRightReleased(int ix, int iy);

    void OnMiddlePressed(int ix, int iy);

    void OnMiddleReleased(int ix, int iy);

    void OnWheelUp(int ix, int iy);

    void OnWheelDown(int ix, int iy);

    void OnMouseMove(int ix, int iy);

    void OnMouseMoveRaw(int ix, int iy);

    bool IsLeftDown() const;

    bool IsMiddleDown() const;

    bool IsRightDown() const;

    int GetPosX() const;

    int GetPosY() const;

    MousePoint GetPos();

    bool EventBufferIsEmpty();

    MouseEvent ReadEvent();

private:
    std::queue<MouseEvent> eventBuffer;
    bool leftIsDown = false;
    bool rightIsDown = false;
    bool mbuttonDown = false;
    int x = 0;
    int y = 0;
};

#endif //D3D11_TUTORIAL_MOUSECLASS_H
