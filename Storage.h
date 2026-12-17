#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <fstream>
#include <string>
#include <vector>
#include "Contact.h"

//Общий интерфейс хранилища
class IContactStorage {
public:
    virtual ~IContactStorage() = default;
    virtual std::vector<Contact> load() = 0;
    virtual bool save(const std::vector<Contact>& contacts) = 0;
};

//Хранение в текстовом файле: одна строка = один контакт
class FileStorage : public IContactStorage {
public:
    explicit FileStorage(const std::string& path) : path_(path) {}

    std::vector<Contact> load() override {
        std::vector<Contact> result;
        std::ifstream in(path_);
        std::string line;
        while (std::getline(in, line)) {
            std::vector<std::wstring> f = split(fromUtf8(line), L'\t');
            if (f.size() < 7) continue;
            Contact c{f[0], f[1], f[2], f[3], f[4], f[5], {}};
            for (const auto& item : split(f[6], L';')) {
                auto p = split(item, L':');
                if (p.size() == 2) c.phones.push_back({p[0], p[1]});
            }
            result.push_back(c);
        }
        return result;
    }

    bool save(const std::vector<Contact>& contacts) override {
        std::ofstream out(path_);
        for (const auto& c : contacts) {
            std::wstring line = c.lastName + L'\t' + c.firstName + L'\t' + c.middleName +
                L'\t' + c.address + L'\t' + c.birthDate + L'\t' + c.email + L'\t';
            for (const auto& p : c.phones) line += p.type + L':' + p.number + L';';
            out << toUtf8(line) << '\n';
        }
        out.flush();
        return out.good();
    }

private:
    std::string path_;

    static std::vector<std::wstring> split(const std::wstring& s, wchar_t sep) {
        std::vector<std::wstring> parts(1);
        for (wchar_t c : s) {
            if (c == sep) parts.push_back(L"");
            else parts.back() += c;
        }
        return parts;
    }
    static std::wstring fromUtf8(const std::string& s) {
        int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
        std::wstring w(n, L'\0');
        if (n) MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
        return w;
    }
    static std::string toUtf8(const std::wstring& w) {
        int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
        std::string s(n, '\0');
        if (n) WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
        return s;
    }
};
