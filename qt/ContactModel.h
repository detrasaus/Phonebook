#pragma once
#include <QAbstractTableModel>
#include <QDate>
#include <QStringList>
#include "PhoneBook.h"

// Модель: «переводчик» между нашим списком контактов и таблицей на экране
class ContactModel : public QAbstractTableModel {
public:
    explicit ContactModel(QObject* parent = nullptr) : QAbstractTableModel(parent) {}

    void setContacts(const std::vector<Contact>& list) {
        beginResetModel();
        book_.contacts = list;
        endResetModel();
    }
    const std::vector<Contact>& contacts() const { return book_.contacts; }
    const Contact& contactAt(int row) const { return book_.contacts[row]; }

    void addContact(const Contact& c) {
        beginInsertRows(QModelIndex(), rowCount(), rowCount());
        book_.add(c);
        endInsertRows();
    }
    void removeContact(int row) {
        beginRemoveRows(QModelIndex(), row, row);
        book_.remove(row);
        endRemoveRows();
    }
    void updateContact(int row, const Contact& c) {
        book_.contacts[row] = c;
        emit dataChanged(index(row, 0), index(row, columnCount() - 1));
    }

    int rowCount(const QModelIndex& parent = QModelIndex()) const override {
        return parent.isValid() ? 0 : (int)book_.contacts.size();
    }
    int columnCount(const QModelIndex& parent = QModelIndex()) const override {
        return parent.isValid() ? 0 : 7;
    }

    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override {
        static const QStringList names = {"Фамилия", "Имя", "Отчество", "Адрес",
                                          "Дата рождения", "Email", "Телефоны"};
        if (orientation == Qt::Horizontal && role == Qt::DisplayRole) return names[section];
        return QVariant();
    }

    // DisplayRole — что видно на экране; UserRole — по чему сортировать
    QVariant data(const QModelIndex& idx, int role = Qt::DisplayRole) const override {
        if (!idx.isValid() || (role != Qt::DisplayRole && role != Qt::UserRole)) return QVariant();
        const Contact& c = book_.contacts[idx.row()];
        int col = idx.column();
        if (col == 4 && role == Qt::UserRole) {
            QDate d = QDate::fromString(QString::fromStdWString(c.birthDate), "dd.MM.yyyy");
            return d.isValid() ? d.toString("yyyyMMdd") : QString();
        }
        if (col == 6) {
            QStringList list;
            for (const Phone& p : c.phones)
                list << QString::fromStdWString(p.type + L" " + p.number);
            return list.join(", ");
        }
        return QString::fromStdWString(PhoneBook::field(c, col));
    }

private:
    PhoneBook book_;
};
