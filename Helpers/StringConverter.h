#ifndef D3D11_TUTORIAL_STRINGCONVERTER_H
#define D3D11_TUTORIAL_STRINGCONVERTER_H
#include <string>

class StringConverter {
public:
    static std::wstring StringToWide(std::string str);

    static std::string WideToString(const wchar_t *wstr);
};

#endif //D3D11_TUTORIAL_STRINGCONVERTER_H
