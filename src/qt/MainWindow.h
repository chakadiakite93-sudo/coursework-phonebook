#pragma once
#include <map>
#include <QMainWindow>
#include "../core/PhoneBook.h"

class ContactTableModel;
class QLabel;
class QLineEdit;
class QSortFilterProxyModel;
class QTableView;

// Главное окно: таблица контактов (сортировка по клику на заголовок),
// поиск по нескольким полям и удаление.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(PhoneBook& book, QWidget* parent = nullptr);

    QTableView* table() const { return table_; }
    ContactTableModel* model() const { return model_; }
    QSortFilterProxyModel* proxy() const { return proxy_; }

    // Перечитать данные из хранилища с учётом текущих условий поиска
    void refresh();

    // Заполнить поле поиска программно (используется и в тестах)
    void setSearchText(Field field, const QString& text);

private slots:
    void resetSearch();
    void addContact();
    void editSelected();
    void deleteSelected();

private:
    PhoneBook& book_;
    ContactTableModel* model_;
    QSortFilterProxyModel* proxy_;
    QTableView* table_;
    QLabel* countLabel_;
    std::map<Field, QLineEdit*> searchEdits_;
};
