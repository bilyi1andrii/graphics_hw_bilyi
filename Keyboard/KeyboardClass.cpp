#include "KeyboardClass.h"

KeyboardClass::KeyboardClass() {
    for (bool &keyState: keyStates)
        keyState = false;
}

bool KeyboardClass::KeyIsPressed(const unsigned char keycode) const {
    return keyStates[keycode];
}

bool KeyboardClass::KeyBufferIsEmpty() const {
    return keyBuffer.empty();
}

bool KeyboardClass::CharBufferIsEmpty() const {
    return charBuffer.empty();
}

KeyboardEvent KeyboardClass::ReadKey() {
    if (keyBuffer.empty()) {
        return {};
    }
    KeyboardEvent e = keyBuffer.front(); //Get first Keyboard Event from queue
    keyBuffer.pop();
    return e;
}

unsigned char KeyboardClass::ReadChar() {
    if (charBuffer.empty()) {
        return 0u;
    }
    unsigned char e = charBuffer.front();
    charBuffer.pop();
    return e; //Returns char
}

void KeyboardClass::OnKeyPressed(const unsigned char key) {
    keyStates[key] = true;
    keyBuffer.emplace(KeyboardEvent::EventType::Press, key);
}

void KeyboardClass::OnKeyReleased(const unsigned char key) {
    keyStates[key] = false;
    keyBuffer.emplace(KeyboardEvent::EventType::Release, key);
}

void KeyboardClass::OnChar(const unsigned char key) {
    charBuffer.push(key);
}

void KeyboardClass::EnableAutoRepeatKeys() {
    autoRepeatKeys = true;
}

void KeyboardClass::DisableAutoRepeatKeys() {
    autoRepeatKeys = false;
}

void KeyboardClass::EnableAutoRepeatChars() {
    autoRepeatChars = true;
}

void KeyboardClass::DisableAutoRepeatChars() {
    autoRepeatChars = false;
}

bool KeyboardClass::IsKeysAutoRepeat() const {
    return autoRepeatKeys;
}

bool KeyboardClass::IsCharsAutoRepeat() const {
    return autoRepeatChars;
}
