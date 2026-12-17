#include <functional>
#include "Console.h"
#include "PhoneBook.h"
#include "Storage.h"
#include "Validator.h"

using Console::print;

// Спрашиваем, пока не введут правильно. optional = можно оставить пустым
std::wstring ask(const std::wstring& prompt, bool optional,
                 const std::function<bool(const std::wstring&)>& valid,
                 bool email = false) {
    while (true) {
        print(prompt + L": ");
        std::wstring s = Console::readLine();
        s = email ? Validator::cleanEmail(s) : Validator::trim(s);
        if ((s.empty() && optional) || (!s.empty() && valid(s))) return s;
        print(L"Ошибка, попробуйте ещё раз.\n");
    }
}

bool any(const std::wstring&) { return true; }

int askNumber(const std::wstring& prompt, int from, int to) {
    std::wstring s = ask(prompt, false, [=](const std::wstring& v) {
        if (v.size() > 6 || v.find_first_not_of(L"0123456789") != std::wstring::npos) return false;
        int n = std::stoi(v);
        return n >= from && n <= to;
    });
    return std::stoi(s);
}

Phone askPhone() {
    const wchar_t* types[] = {L"рабочий", L"домашний", L"служебный"};
    int t = askNumber(L"Тип: 1-рабочий, 2-домашний, 3-служебный", 1, 3);
    return {types[t - 1], ask(L"Номер", false, Validator::isPhone)};
}

// field: 0..5 — текстовые поля контакта
void editField(Contact& c, int field) {
    switch (field) {
        case 0: c.lastName = ask(L"Фамилия", false, Validator::isName); break;
        case 1: c.firstName = ask(L"Имя", false, Validator::isName); break;
        case 2: c.middleName = ask(L"Отчество (можно пусто)", true, Validator::isName); break;
        case 3: c.address = ask(L"Адрес (можно пусто)", true, any); break;
        case 4: c.birthDate = ask(L"Дата рождения ДД.ММ.ГГГГ (можно пусто)", true, Validator::isBirthDate); break;
        case 5: c.email = ask(L"Email", false, Validator::isEmail, true); break;
    }
}

void editPhones(Contact& c) {
    while (true) {
        for (size_t i = 0; i < c.phones.size(); ++i)
            print(std::to_wstring(i + 1) + L") " + c.phones[i].type + L" " + c.phones[i].number + L"\n");
        int a = askNumber(L"1-добавить, 2-удалить, 3-изменить, 0-готово", 0, 3);
        if (a == 0) return;
        if (a == 1) { c.phones.push_back(askPhone()); continue; }
        if (a == 2 && c.phones.size() == 1) { print(L"Нужен хотя бы один номер.\n"); continue; }
        int i = askNumber(L"Какой по счёту", 1, (int)c.phones.size()) - 1;
        if (a == 2) c.phones.erase(c.phones.begin() + i);
        else c.phones[i] = askPhone();
    }
}

void show(size_t i, const Contact& c) {
    print(std::to_wstring(i + 1) + L". " + c.lastName + L" " + c.firstName + L" " + c.middleName +
          L" | " + c.address + L" | " + c.birthDate + L" | " + c.email + L" | " +
          PhoneBook::field(c, 6) + L"\n");
}

const wchar_t* FIELDS = L"0-фамилия 1-имя 2-отчество 3-адрес 4-дата 5-email 6-телефоны";

int main() {
    FileStorage file("contacts.txt");      // здесь потом будет выбор: файл или БД
    IContactStorage& storage = file;
    PhoneBook book;
    book.contacts = storage.load();

    while (true) {
        int cmd = askNumber(L"\n1-список 2-добавить 3-удалить 4-изменить 5-сортировать 6-поиск 0-выход", 0, 6);
        int n = (int)book.contacts.size();
        bool changed = false;
        if (cmd == 0) break;
        if (cmd == 1) {
            for (int i = 0; i < n; ++i) show(i, book.contacts[i]);
        } else if (cmd == 2) {
            Contact c;
            for (int f = 0; f < 6; ++f) editField(c, f);
            c.phones.push_back(askPhone());
            editPhones(c);
            book.add(c);
            changed = true;
        } else if ((cmd == 3 || cmd == 4) && n > 0) {
            int i = askNumber(L"Номер контакта из списка", 1, n) - 1;
            if (cmd == 3) book.remove(i);
            else {
                int f = askNumber(std::wstring(L"Что изменить: ") + FIELDS, 0, 6);
                if (f == 6) editPhones(book.contacts[i]);
                else editField(book.contacts[i], f);
            }
            changed = true;
        } else if (cmd == 5) {
            book.sortBy(askNumber(FIELDS, 0, 6));
            for (int i = 0; i < n; ++i) show(i, book.contacts[i]); 
            changed = true;
        } else if (cmd == 6) {
            std::vector<std::pair<int, std::wstring>> filters;
            do {
                int f = askNumber(std::wstring(L"Поле: ") + FIELDS, 0, 6);
                filters.push_back({f, ask(L"Что искать", false, any)});
            } while (askNumber(L"Ещё условие? 1-да 0-нет", 0, 1) == 1);
            for (int i = 0; i < n; ++i) {
                bool ok = true;
                for (const auto& q : filters)
                    ok = ok && PhoneBook::matches(book.contacts[i], q.first, q.second);
                if (ok) show(i, book.contacts[i]);
            }
        }
        if (changed && !storage.save(book.contacts)) print(L"Не удалось сохранить файл!\n");
    }
}
