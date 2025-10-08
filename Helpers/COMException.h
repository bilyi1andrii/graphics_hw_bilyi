#ifndef D3D11_TUTORIAL_COMEXCEPTION_H
#define D3D11_TUTORIAL_COMEXCEPTION_H

#include <exception>
#include <comdef.h>
#include <functional>
#include <windows.h>

#include "StringConverter.h"

#define COM_ERROR_IF_FAILED(hr, msg) if (FAILED(hr)) throw COMException(hr, msg, __FILE__, __FUNCTION__, __LINE__)

class COMException : public std::exception {
public:
    COMException(HRESULT hr, const std::string &msg,
                 const std::string &file, const std::string &function, int line) {
        _com_error error(hr);
        whatmsg = "Msg: " + msg + "\n";

        // Convert COM error message from wchar_t* to narrow string
        whatmsg += StringConverter::WideToString(error.ErrorMessage());
        whatmsg += "\nFile: " + file;
        whatmsg += "\nFunction: " + function;
        whatmsg += "\nLine: " + std::to_string(line);
    }

    const char *what() const noexcept override {
        return whatmsg.c_str();
    }

private:
    std::string whatmsg;
};

#endif // D3D11_TUTORIAL_COMEXCEPTION_H
