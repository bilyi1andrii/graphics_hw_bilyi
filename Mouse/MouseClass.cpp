#include "MouseClass.h"

void MouseClass::OnLeftPressed(int ix, int iy) {
    leftIsDown = true;
    MouseEvent me(MouseEvent::EventType::LPress, ix, iy);
    eventBuffer.emplace(me);
}

void MouseClass::OnLeftReleased(int ix, int iy) {
    leftIsDown = false;
    eventBuffer.emplace(MouseEvent::EventType::LRelease, ix, iy);
}

void MouseClass::OnRightPressed(int ix, int iy) {
    rightIsDown = true;
    eventBuffer.emplace(MouseEvent::EventType::RPress, ix, iy);
}

void MouseClass::OnRightReleased(int ix, int iy) {
    rightIsDown = false;
    eventBuffer.emplace(MouseEvent::EventType::RRelease, ix, iy);
}

void MouseClass::OnMiddlePressed(int ix, int iy) {
    mbuttonDown = true;
    eventBuffer.emplace(MouseEvent::EventType::MPress, ix, iy);
}

void MouseClass::OnMiddleReleased(int ix, int iy) {
    mbuttonDown = false;
    eventBuffer.emplace(MouseEvent::EventType::MRelease, ix, iy);
}

void MouseClass::OnWheelUp(int ix, int iy) {
    eventBuffer.emplace(MouseEvent::EventType::WheelUp, ix, iy);
}

void MouseClass::OnWheelDown(int ix, int iy) {
    eventBuffer.emplace(MouseEvent::EventType::WheelDown, ix, iy);
}

void MouseClass::OnMouseMove(int ix, int iy) {
    x = ix;
    y = iy;
    eventBuffer.emplace(MouseEvent::EventType::Move, ix, iy);
}

void MouseClass::OnMouseMoveRaw(int ix, int iy) {
    eventBuffer.emplace(MouseEvent::EventType::RAW_MOVE, ix, iy);
}


bool MouseClass::IsLeftDown() const {
    return leftIsDown;
}

bool MouseClass::IsMiddleDown() const {
    return mbuttonDown;
}

bool MouseClass::IsRightDown() const {
    return rightIsDown;
}

int MouseClass::GetPosX() const {
    return x;
}

int MouseClass::GetPosY() const {
    return y;
}

MousePoint MouseClass::GetPos() {
    return {x, y};
}

bool MouseClass::EventBufferIsEmpty() {
    return eventBuffer.empty();
}

MouseEvent MouseClass::ReadEvent() {
    if (eventBuffer.empty()) {
        return {};
    }
    MouseEvent e = eventBuffer.front(); //Get first event from buffer
    eventBuffer.pop(); //Remove first event from buffer
    return e;
}
