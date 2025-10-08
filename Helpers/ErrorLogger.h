#ifndef D3D11_TUTORIAL_ERRORLOGGER_H
#define D3D11_TUTORIAL_ERRORLOGGER_H

#include <Windows.h>
#include "COMException.h"

class ErrorLogger {
public:
    static void Log(const std::string &message);

    static void Log(HRESULT hr, const std::string &message);

    static void Log(HRESULT hr, const std::wstring &message);

    static void Log(COMException &exception);
};

#endif //D3D11_TUTORIAL_ERRORLOGGER_H
