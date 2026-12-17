#pragma once
#include <ctime>
#include <regex>
#include <string>

//Проверка и очистка введённых данных
namespace Validator {

inline std::wstring trim(const std::wstring& s) {
    return std::regex_replace(s, std::wregex(L"^\\s+|\\s+$"), L"");
}

//Начинается с буквы, внутри буквы/цифры/дефис/пробел, в конце не дефис
inline bool isName(const std::wstring& s) {
    static const std::wregex re(
        L"^[A-Za-zА-Яа-яЁё]([A-Za-zА-Яа-яЁё0-9 -]*[A-Za-zА-Яа-яЁё0-9])?$");
    return std::regex_match(s, re);
}

inline bool isPhone(const std::wstring& s) {
    static const std::wregex re(
        L"^(\\+7|8)([0-9]{10}|\\([0-9]{3}\\)([0-9]{7}|[0-9]{3}-[0-9]{2}-[0-9]{2}))$");
    return std::regex_match(s, re);
}

//Убираем пробелы по краям и вокруг @
inline std::wstring cleanEmail(const std::wstring& s) {
    return std::regex_replace(trim(s), std::wregex(L"\\s*@\\s*"), L"@");
}

inline bool isEmail(const std::wstring& s) {
    static const std::wregex re(L"^[A-Za-z0-9]+@[A-Za-z0-9]+(\\.[A-Za-z0-9]+)+$");
    return std::regex_match(s, re);
}

//Формат ДД.ММ.ГГГГ, реальная дата раньше сегодняшней
inline bool isBirthDate(const std::wstring& s) {
    static const std::wregex re(L"^([0-9]{2})\\.([0-9]{2})\\.([0-9]{4})$");
    std::wsmatch m;
    if (!std::regex_match(s, m, re)) return false;
    int d = std::stoi(m[1].str()), mo = std::stoi(m[2].str()), y = std::stoi(m[3].str());
    if (y < 1 || mo < 1 || mo > 12) return false;
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) days[1] = 29;
    if (d < 1 || d > days[mo - 1]) return false;
    std::time_t t = std::time(nullptr);
    std::tm now = *std::localtime(&t);
    int today = (now.tm_year + 1900) * 10000 + (now.tm_mon + 1) * 100 + now.tm_mday;
    return y * 10000 + mo * 100 + d < today;
}

}
