#include "StringConverter.h"

#include "AdapterReader.h"

std::wstring StringConverter::StringToWide(std::string str) {
    std::wstring wide_string(str.begin(), str.end());
    return wide_string;
}

std::string StringConverter::WideToString(const wchar_t *wstr) {
    if (!wstr) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, wstr, -1, nullptr, 0, nullptr, nullptr);
    std::string result(len - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wstr, -1, result.data(), len, nullptr, nullptr);
    return result;
}
