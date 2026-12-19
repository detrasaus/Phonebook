QT += core gui widgets sql
CONFIG += c++17
TARGET = phonebook_qt
TEMPLATE = app
INCLUDEPATH += $$PWD/..
HEADERS += ContactModel.h ContactDialog.h MainWindow.h PostgresStorage.h \
           ../Contact.h ../Validator.h ../PhoneBook.h ../Storage.h
SOURCES += main.cpp
