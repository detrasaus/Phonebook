#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdlib>
#include <string>

//Ввод и вывод русского текста в консоли Windows
namespace Console {

inline void print(const std::wstring& s) {
    DWORD written;
    WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), s.c_str(),
                  (DWORD)s.size(), &written, nullptr);
}

inline std::wstring readLine() {
    wchar_t buf[1024];
    DWORD n = 0;
    if (!ReadConsoleW(GetStdHandle(STD_INPUT_HANDLE), buf, 1024, &n, nullptr) || n == 0)
        std::exit(0);
    std::wstring s(buf, n);
    while (!s.empty() && (s.back() == L'\n' || s.back() == L'\r')) s.pop_back();
    for (wchar_t& c : s)
        if (c == L'\t') c = L' ';   //табуляция занята под разделитель в файле
    return s;
}

}
