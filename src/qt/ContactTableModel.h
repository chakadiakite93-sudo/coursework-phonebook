#pragma once
#include <string>
#include <utility>
#include <vector>
#include <QAbstractTableModel>
#include "../core/PhoneBook.h"

// Модель таблицы контактов для QTableView.
// Данные берёт из PhoneBook (PhoneBook::search), поэтому не зависит от типа хранилища.
class ContactTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Column { FirstName, LastName, Patronymic, BirthDate, Email, Phones, Address, ColumnCount };

    // Роль для сортировки: дата -> QDate, остальное -> строка
    static constexpr int SortRole = Qt::UserRole;

    explicit ContactTableModel(PhoneBook& book, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

    // Перечитать данные из хранилища; criteria — условия поиска (все должны выполняться)
    void reload(const std::vector<std::pair<Field, std::string>>& criteria = {});

    const Contact& contactAt(int row) const { return contacts_.at(static_cast<size_t>(row)); }

private:
    PhoneBook& book_;
    std::vector<Contact> contacts_;
};
