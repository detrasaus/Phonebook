#pragma once
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QTableView>
#include <QVBoxLayout>
#include "ContactDialog.h"
#include "ContactModel.h"
#include "Storage.h"

// Главное окно: таблица, кнопки, поиск
class MainWindow : public QMainWindow {
public:
    MainWindow(IContactStorage* storage, const QString& mode) : storage_(storage) {
        setWindowTitle("Телефонный справочник — " + mode);
        resize(1100, 500);

        model_ = new ContactModel(this);
        model_->setContacts(storage_->load());

        // proxy стоит между моделью и таблицей и даёт сортировку и поиск
        proxy_ = new QSortFilterProxyModel(this);
        proxy_->setSourceModel(model_);
        proxy_->setSortRole(Qt::UserRole);
        proxy_->setSortCaseSensitivity(Qt::CaseInsensitive);
        proxy_->setFilterCaseSensitivity(Qt::CaseInsensitive);

        view_ = new QTableView;
        view_->setModel(proxy_);
        view_->setSortingEnabled(true);                 // клик по заголовку сортирует
        view_->sortByColumn(0, Qt::AscendingOrder);
        view_->setSelectionBehavior(QAbstractItemView::SelectRows);
        view_->setSelectionMode(QAbstractItemView::SingleSelection);
        view_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        view_->verticalHeader()->hide();
        view_->resizeColumnsToContents();
        view_->horizontalHeader()->setStretchLastSection(true);
        connect(view_, &QTableView::doubleClicked, this, [this]() { editContact(); });

        auto* addBtn = new QPushButton("Добавить");
        auto* editBtn = new QPushButton("Изменить");
        auto* delBtn = new QPushButton("Удалить");
        connect(addBtn, &QPushButton::clicked, this, [this]() { addContact(); });
        connect(editBtn, &QPushButton::clicked, this, [this]() { editContact(); });
        connect(delBtn, &QPushButton::clicked, this, [this]() { removeContact(); });

        fieldBox_ = new QComboBox;
        fieldBox_->addItem("Все поля");
        for (int i = 0; i < model_->columnCount(); ++i)
            fieldBox_->addItem(model_->headerData(i, Qt::Horizontal).toString());
        search_ = new QLineEdit;
        search_->setPlaceholderText("Поиск...");
        auto applyFilter = [this]() {
            proxy_->setFilterKeyColumn(fieldBox_->currentIndex() - 1);   // -1 = все столбцы
            proxy_->setFilterFixedString(search_->text());
        };
        connect(search_, &QLineEdit::textChanged, this, applyFilter);
        connect(fieldBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, applyFilter);

        auto* top = new QHBoxLayout;
        top->addWidget(addBtn);
        top->addWidget(editBtn);
        top->addWidget(delBtn);
        top->addStretch();
        top->addWidget(new QLabel("Поиск в:"));
        top->addWidget(fieldBox_);
        top->addWidget(search_);

        auto* central = new QWidget;
        auto* layout = new QVBoxLayout(central);
        layout->addLayout(top);
        layout->addWidget(view_);
        setCentralWidget(central);
    }

private:
    // Номер строки в модели (таблица может быть отсортирована или отфильтрована)
    int currentRow() {
        QModelIndex idx = view_->currentIndex();
        if (!idx.isValid()) {
            QMessageBox::information(this, "Нет выбора", "Сначала выберите контакт в таблице.");
            return -1;
        }
        return proxy_->mapToSource(idx).row();
    }

    void save() {
        if (!storage_->save(model_->contacts()))
            QMessageBox::critical(this, "Ошибка", "Не удалось сохранить данные.");
    }

    void addContact() {
        ContactDialog dlg(Contact(), this);
        if (dlg.exec() == QDialog::Accepted) {
            model_->addContact(dlg.contact());
            save();
        }
    }

    void editContact() {
        int row = currentRow();
        if (row < 0) return;
        ContactDialog dlg(model_->contactAt(row), this);
        if (dlg.exec() == QDialog::Accepted) {
            model_->updateContact(row, dlg.contact());
            save();
        }
    }

    void removeContact() {
        int row = currentRow();
        if (row < 0) return;
        if (QMessageBox::question(this, "Удаление", "Удалить выбранный контакт?") != QMessageBox::Yes)
            return;
        model_->removeContact(row);
        save();
    }

    IContactStorage* storage_;
    ContactModel* model_;
    QSortFilterProxyModel* proxy_;
    QTableView* view_;
    QComboBox* fieldBox_;
    QLineEdit* search_;
};
