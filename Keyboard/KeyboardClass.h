#ifndef D3D11_TUTORIAL_KEYBOARDCLASS_H
#define D3D11_TUTORIAL_KEYBOARDCLASS_H

#include "KeyboardEvent.h"
#include <queue>

class KeyboardClass {
public:
    KeyboardClass();

    bool KeyIsPressed(unsigned char keycode) const;

    bool KeyBufferIsEmpty() const;

    bool CharBufferIsEmpty() const;

    KeyboardEvent ReadKey();

    unsigned char ReadChar();

    void OnKeyPressed(unsigned char key);

    void OnKeyReleased(unsigned char key);

    void OnChar(unsigned char key);

    void EnableAutoRepeatKeys();

    void DisableAutoRepeatKeys();

    void EnableAutoRepeatChars();

    void DisableAutoRepeatChars();

    bool IsKeysAutoRepeat() const;

    bool IsCharsAutoRepeat() const;

private:
    bool autoRepeatKeys = false;
    bool autoRepeatChars = false;
    bool keyStates[256]{};
    std::queue<KeyboardEvent> keyBuffer;
    std::queue<unsigned char> charBuffer;
};


#endif //D3D11_TUTORIAL_KEYBOARDCLASS_H
