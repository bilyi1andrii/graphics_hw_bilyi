#ifndef D3D11_TUTORIAL_KEYBOARDEVENT_H
#define D3D11_TUTORIAL_KEYBOARDEVENT_H

class KeyboardEvent {
public:
    enum EventType {
        Press,
        Release,
        Invalid
    };

    KeyboardEvent();

    KeyboardEvent(EventType type, unsigned char key);

    bool IsPress() const;

    bool IsRelease() const;

    bool IsValid() const;

    unsigned char GetKeyCode() const;

private:
    EventType type;
    unsigned char key;
};

#endif //D3D11_TUTORIAL_KEYBOARDEVENT_H
