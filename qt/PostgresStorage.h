#pragma once
#include <QDate>
#include <QMap>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include "Storage.h"

// Хранение в PostgreSQL: таблица contacts и таблица phones (связь «один ко многим»)
class PostgresStorage : public IContactStorage {
public:
    PostgresStorage(const QString& host, int port, const QString& dbName,
                    const QString& user, const QString& password) {
        db_ = QSqlDatabase::addDatabase("QPSQL", "phonebook");
        db_.setHostName(host);
        db_.setPort(port);
        db_.setDatabaseName(dbName);
        db_.setUserName(user);
        db_.setPassword(password);
    }

    // Подключаемся и создаём таблицы, если их ещё нет
    bool open(QString* error) {
        if (!db_.open()) {
            *error = db_.lastError().text();
            return false;
        }
        QSqlQuery q(db_);
        bool ok = q.exec(
            "CREATE TABLE IF NOT EXISTS contacts ("
            "id SERIAL PRIMARY KEY, last_name TEXT NOT NULL, first_name TEXT NOT NULL, "
            "middle_name TEXT NOT NULL DEFAULT '', address TEXT NOT NULL DEFAULT '', "
            "birth_date DATE, email TEXT NOT NULL)")
            && q.exec(
            "CREATE TABLE IF NOT EXISTS phones ("
            "id SERIAL PRIMARY KEY, "
            "contact_id INTEGER NOT NULL REFERENCES contacts(id) ON DELETE CASCADE, "
            "phone_type TEXT NOT NULL, phone_number TEXT NOT NULL)");
        if (!ok) *error = q.lastError().text();
        return ok;
    }

    std::vector<Contact> load() override {
        std::vector<Contact> result;
        QMap<int, int> position;          // id контакта -> место в списке result
        QSqlQuery q(db_);
        q.exec("SELECT id, last_name, first_name, middle_name, address, birth_date, email "
               "FROM contacts ORDER BY id");
        while (q.next()) {
            Contact c;
            c.lastName = q.value(1).toString().toStdWString();
            c.firstName = q.value(2).toString().toStdWString();
            c.middleName = q.value(3).toString().toStdWString();
            c.address = q.value(4).toString().toStdWString();
            c.birthDate = q.value(5).isNull() ? std::wstring()
                : q.value(5).toDate().toString("dd.MM.yyyy").toStdWString();
            c.email = q.value(6).toString().toStdWString();
            position[q.value(0).toInt()] = (int)result.size();
            result.push_back(c);
        }
        q.exec("SELECT contact_id, phone_type, phone_number FROM phones ORDER BY id");
        while (q.next()) {
            int i = position.value(q.value(0).toInt(), -1);
            if (i >= 0)
                result[i].phones.push_back(Phone{q.value(1).toString().toStdWString(),
                                                 q.value(2).toString().toStdWString()});
        }
        return result;
    }

    // Перезаписываем всё внутри одной транзакции: либо сохранилось всё, либо ничего
    bool save(const std::vector<Contact>& contacts) override {
        if (!db_.transaction()) return false;
        QSqlQuery q(db_);
        bool ok = q.exec("DELETE FROM phones") && q.exec("DELETE FROM contacts");
        for (size_t i = 0; ok && i < contacts.size(); ++i) {
            const Contact& c = contacts[i];
            q.prepare("INSERT INTO contacts (last_name, first_name, middle_name, address, "
                      "birth_date, email) VALUES (?, ?, ?, ?, ?, ?) RETURNING id");
            q.addBindValue(QString::fromStdWString(c.lastName));
            q.addBindValue(QString::fromStdWString(c.firstName));
            q.addBindValue(QString::fromStdWString(c.middleName));
            q.addBindValue(QString::fromStdWString(c.address));
            QDate d = QDate::fromString(QString::fromStdWString(c.birthDate), "dd.MM.yyyy");
            q.addBindValue(d.isValid() ? QVariant(d) : QVariant(QVariant::Date));
            q.addBindValue(QString::fromStdWString(c.email));
            ok = q.exec() && q.next();
            if (!ok) break;
            int id = q.value(0).toInt();
            q.finish();
            for (const Phone& p : c.phones) {
                QSqlQuery pq(db_);
                pq.prepare("INSERT INTO phones (contact_id, phone_type, phone_number) VALUES (?, ?, ?)");
                pq.addBindValue(id);
                pq.addBindValue(QString::fromStdWString(p.type));
                pq.addBindValue(QString::fromStdWString(p.number));
                if (!pq.exec()) { ok = false; break; }
            }
        }
        if (ok) return db_.commit();
        db_.rollback();
        return false;
    }

private:
    QSqlDatabase db_;
};
