#include "KeyboardEvent.h"

KeyboardEvent::KeyboardEvent()
    : type(Invalid),
      key(0u) {
}

KeyboardEvent::KeyboardEvent(const EventType type, const unsigned char key)
    : type(type),
      key(key) {
}

bool KeyboardEvent::IsPress() const {
    return type == Press;
}

bool KeyboardEvent::IsRelease() const {
    return type == Release;
}

bool KeyboardEvent::IsValid() const {
    return type != Invalid;
}

unsigned char KeyboardEvent::GetKeyCode() const {
    return key;
}
