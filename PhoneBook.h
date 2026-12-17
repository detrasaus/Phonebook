#pragma once
#include <algorithm>
#include <cwctype>
#include <vector>
#include "Contact.h"

//Список контактов и действия над ним 
class PhoneBook {
public:
    std::vector<Contact> contacts;

    void add(const Contact& c) { contacts.push_back(c); }
    void remove(size_t i) { contacts.erase(contacts.begin() + i); }

    //Поля: 0 фамилия, 1 имя, 2 отчество, 3 адрес, 4 дата, 5 email, 6 телефоны
    static std::wstring field(const Contact& c, int f) {
        switch (f) {
            case 0: return c.lastName;
            case 1: return c.firstName;
            case 2: return c.middleName;
            case 3: return c.address;
            case 4: return c.birthDate;
            case 5: return c.email;
        }
        std::wstring s;
        for (const auto& p : c.phones) s += p.type + L" " + p.number + L" ";
        return s;
    }

    void sortBy(int f) {
        std::sort(contacts.begin(), contacts.end(),
            [f](const Contact& a, const Contact& b) { return key(a, f) < key(b, f); });
    }

    //Подходит ли контакт: текст query содержится в поле f
    static bool matches(const Contact& c, int f, const std::wstring& query) {
        return lower(field(c, f)).find(lower(query)) != std::wstring::npos;
    }

private:
    static std::wstring lower(std::wstring s) {
        for (wchar_t& c : s) {
            if (c >= L'А' && c <= L'Я') c += 32;
            else if (c == L'Ё') c = L'ё';
            else c = std::towlower(c);
        }
        return s;
    }
    //Дату ДД.ММ.ГГГГ превращаем в ГГГГММДД, чтобы сортировать по времени
    static std::wstring key(const Contact& c, int f) {
        const std::wstring& d = c.birthDate;
        if (f == 4 && d.size() == 10) return d.substr(6) + d.substr(3, 2) + d.substr(0, 2);
        return lower(field(c, f));
    }
};
