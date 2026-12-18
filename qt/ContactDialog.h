#pragma once
#include <QCheckBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QInputDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include "Contact.h"
#include "Validator.h"

// Окно создания и редактирования одного контакта
class ContactDialog : public QDialog {
public:
    explicit ContactDialog(const Contact& c, QWidget* parent = nullptr)
        : QDialog(parent), phones_(c.phones) {
        setWindowTitle("Контакт");
        last_ = new QLineEdit(QString::fromStdWString(c.lastName));
        first_ = new QLineEdit(QString::fromStdWString(c.firstName));
        middle_ = new QLineEdit(QString::fromStdWString(c.middleName));
        address_ = new QLineEdit(QString::fromStdWString(c.address));
        email_ = new QLineEdit(QString::fromStdWString(c.email));

        QDate d = QDate::fromString(QString::fromStdWString(c.birthDate), "dd.MM.yyyy");
        birthOn_ = new QCheckBox("Указать");
        birth_ = new QDateEdit(d.isValid() ? d : QDate(2000, 1, 1));
        birth_->setDisplayFormat("dd.MM.yyyy");
        birth_->setCalendarPopup(true);
        birth_->setDateRange(QDate(1900, 1, 1), QDate::currentDate().addDays(-1));
        birthOn_->setChecked(d.isValid());
        birth_->setEnabled(d.isValid());
        connect(birthOn_, &QCheckBox::toggled, birth_, &QWidget::setEnabled);
        auto* birthRow = new QHBoxLayout;
        birthRow->addWidget(birthOn_);
        birthRow->addWidget(birth_);

        phoneList_ = new QListWidget;
        auto* addBtn = new QPushButton("Добавить номер");
        auto* delBtn = new QPushButton("Удалить номер");
        connect(addBtn, &QPushButton::clicked, this, [this]() { addPhone(); });
        connect(delBtn, &QPushButton::clicked, this, [this]() { removePhone(); });
        auto* phoneButtons = new QHBoxLayout;
        phoneButtons->addWidget(addBtn);
        phoneButtons->addWidget(delBtn);

        auto* form = new QFormLayout;
        form->addRow("Фамилия *", last_);
        form->addRow("Имя *", first_);
        form->addRow("Отчество", middle_);
        form->addRow("Адрес", address_);
        form->addRow("Дата рождения", birthRow);
        form->addRow("Email *", email_);
        form->addRow("Телефоны *", phoneList_);
        form->addRow("", phoneButtons);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        buttons->button(QDialogButtonBox::Ok)->setText("Сохранить");
        buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

        auto* layout = new QVBoxLayout(this);
        layout->addLayout(form);
        layout->addWidget(buttons);
        refreshPhones();
    }

    const Contact& contact() const { return result_; }

    // Вызывается при нажатии «Сохранить»: сначала проверка, потом закрытие окна
    void accept() override {
        Contact c;
        c.lastName = Validator::trim(last_->text().toStdWString());
        c.firstName = Validator::trim(first_->text().toStdWString());
        c.middleName = Validator::trim(middle_->text().toStdWString());
        c.address = Validator::trim(address_->text().toStdWString());
        c.email = Validator::cleanEmail(email_->text().toStdWString());
        c.birthDate = birthOn_->isChecked()
            ? birth_->date().toString("dd.MM.yyyy").toStdWString() : std::wstring();
        c.phones = phones_;

        QString error = check(c);
        if (!error.isEmpty()) {
            QMessageBox::warning(this, "Ошибка ввода", error);
            return;
        }
        result_ = c;
        QDialog::accept();
    }

private:
    static QString check(const Contact& c) {
        const QString rule = " — только буквы, цифры, пробел и дефис; начинается с буквы, не заканчивается дефисом.";
        if (!Validator::isName(c.lastName)) return "Фамилия" + rule;
        if (!Validator::isName(c.firstName)) return "Имя" + rule;
        if (!c.middleName.empty() && !Validator::isName(c.middleName)) return "Отчество" + rule;
        if (!Validator::isEmail(c.email)) return "Email: латинские буквы и цифры, например ivan@mail.ru";
        if (c.phones.empty()) return "Добавьте хотя бы один номер телефона.";
        return QString();
    }

    void addPhone() {
        bool ok = false;
        QStringList types = {"рабочий", "домашний", "служебный"};
        QString type = QInputDialog::getItem(this, "Тип номера", "Тип:", types, 0, false, &ok);
        if (!ok) return;
        while (true) {
            QString number = QInputDialog::getText(this, "Номер", "Номер телефона:",
                                                   QLineEdit::Normal, "", &ok);
            if (!ok) return;
            number = number.trimmed();
            if (Validator::isPhone(number.toStdWString())) {
                phones_.push_back(Phone{type.toStdWString(), number.toStdWString()});
                refreshPhones();
                return;
            }
            QMessageBox::warning(this, "Ошибка",
                "Номер в формате +78121234567, 8(812)123-45-67 и т.п.");
        }
    }

    void removePhone() {
        int row = phoneList_->currentRow();
        if (row < 0) return;
        phones_.erase(phones_.begin() + row);
        refreshPhones();
    }

    void refreshPhones() {
        phoneList_->clear();
        for (const Phone& p : phones_)
            phoneList_->addItem(QString::fromStdWString(p.type + L" " + p.number));
    }

    QLineEdit *last_, *first_, *middle_, *address_, *email_;
    QCheckBox* birthOn_;
    QDateEdit* birth_;
    QListWidget* phoneList_;
    std::vector<Phone> phones_;
    Contact result_;
};
