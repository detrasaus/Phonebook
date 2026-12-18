#include <QApplication>
#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <QSettings>
#include <memory>
#include "MainWindow.h"
#include "PostgresStorage.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // Выбор хранилища: файл config.ini рядом с программой
    QString dir = QCoreApplication::applicationDirPath();
    QString configPath = QDir(dir).filePath("config.ini");
    QSettings cfg(configPath, QSettings::IniFormat);
    if (!QFile::exists(configPath)) {               // первый запуск: создаём файл по умолчанию
        cfg.setValue("storage/type", "file");
        cfg.setValue("storage/file", "contacts.txt");
        cfg.setValue("postgres/host", "localhost");
        cfg.setValue("postgres/port", 5432);
        cfg.setValue("postgres/database", "phonebook");
        cfg.setValue("postgres/user", "postgres");
        cfg.setValue("postgres/password", "");
        cfg.sync();
    }

    std::unique_ptr<IContactStorage> storage;
    QString mode;
    if (cfg.value("storage/type", "file").toString().toLower() == "postgres") {
        auto pg = std::make_unique<PostgresStorage>(
            cfg.value("postgres/host", "localhost").toString(),
            cfg.value("postgres/port", 5432).toInt(),
            cfg.value("postgres/database", "phonebook").toString(),
            cfg.value("postgres/user", "postgres").toString(),
            cfg.value("postgres/password").toString());
        QString error;
        if (!pg->open(&error)) {
            QMessageBox::critical(nullptr, "Ошибка базы данных",
                                  "Не удалось подключиться к PostgreSQL:\n" + error);
            return 1;
        }
        storage = std::move(pg);
        mode = "PostgreSQL";
    } else {
        QString path = QDir(dir).filePath(cfg.value("storage/file", "contacts.txt").toString());
        storage = std::make_unique<FileStorage>(std::string(path.toLocal8Bit().constData()));
        mode = "файл";
    }

    MainWindow window(storage.get(), mode);
    window.show();
    return app.exec();
}
