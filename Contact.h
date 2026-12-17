#pragma once
#include <string>
#include <vector>

//Один телефон: тип ("рабочий", "домашний", "служебный") и номер
struct Phone {
    std::wstring type;
    std::wstring number;
};

//Один контакт справочника
struct Contact {
    std::wstring lastName, firstName, middleName;
    std::wstring address, birthDate, email;
    std::vector<Phone> phones;
};
