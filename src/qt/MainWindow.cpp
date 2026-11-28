#include "MainWindow.h"
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QStatusBar>
#include <QTableView>
#include <QVBoxLayout>
#include "ContactTableModel.h"

MainWindow::MainWindow(PhoneBook& book, QWidget* parent)
    : QMainWindow(parent), book_(book) {
    setWindowTitle("Телефонный справочник");

    // ---- модель + сортировка ----
    model_ = new ContactTableModel(book_, this);
    proxy_ = new QSortFilterProxyModel(this);
    proxy_->setSourceModel(model_);
    proxy_->setSortRole(ContactTableModel::SortRole);
    proxy_->setSortCaseSensitivity(Qt::CaseInsensitive);

    // ---- таблица ----
    table_ = new QTableView(this);
    table_->setModel(proxy_);
    table_->setSortingEnabled(true);                      // сортировка по клику на заголовок
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setAlternatingRowColors(true);
    // столбцы подгоняются под содержимое (и при обновлении данных), последний растягивается
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->verticalHeader()->setVisible(false);

    // ---- панель поиска: по одному полю ввода на каждый столбец ----
    auto* searchBox = new QGroupBox("Поиск по нескольким полям (должны совпасть все заполненные)", this);
    auto* searchLayout = new QHBoxLayout(searchBox);

    struct Item { Field field; const char* placeholder; };
    const Item items[] = {
        {Field::FirstName, "Имя"},        {Field::LastName, "Фамилия"},
        {Field::Patronymic, "Отчество"},  {Field::BirthDate, "Дата рождения"},
        {Field::Email, "Email"},          {Field::Phone, "Телефон"},
        {Field::Address, "Адрес"},
    };
    for (const auto& it : items) {
        auto* edit = new QLineEdit(searchBox);
        edit->setPlaceholderText(QString::fromUtf8(it.placeholder));
        edit->setClearButtonEnabled(true);
        connect(edit, &QLineEdit::textChanged, this, [this]() { refresh(); });
        searchLayout->addWidget(edit);
        searchEdits_[it.field] = edit;
    }
    auto* resetButton = new QPushButton("Сбросить", searchBox);
    connect(resetButton, &QPushButton::clicked, this, &MainWindow::resetSearch);
    searchLayout->addWidget(resetButton);

    // ---- кнопки действий ----
    auto* deleteButton = new QPushButton("Удалить", this);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::deleteSelected);
    auto* buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(deleteButton);

    // ---- компоновка ----
    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->addWidget(searchBox);
    layout->addWidget(table_, 1);
    layout->addLayout(buttons);
    setCentralWidget(central);

    countLabel_ = new QLabel(this);
    statusBar()->addWidget(countLabel_);

    refresh();
    table_->sortByColumn(ContactTableModel::LastName, Qt::AscendingOrder);
}

void MainWindow::refresh() {
    std::vector<std::pair<Field, std::string>> criteria;
    for (const auto& [field, edit] : searchEdits_) {
        const QString text = edit->text().trimmed();
        if (!text.isEmpty()) criteria.push_back({field, text.toUtf8().toStdString()});
    }
    model_->reload(criteria);
    countLabel_->setText(QString("Контактов: %1").arg(model_->rowCount()));
}

void MainWindow::setSearchText(Field field, const QString& text) {
    auto it = searchEdits_.find(field);
    if (it != searchEdits_.end()) it->second->setText(text);
}

void MainWindow::resetSearch() {
    for (auto& entry : searchEdits_) {
        entry.second->blockSignals(true);
        entry.second->clear();
        entry.second->blockSignals(false);
    }
    refresh();
}

void MainWindow::deleteSelected() {
    const QModelIndexList rows = table_->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        QMessageBox::information(this, "Удаление", "Выберите контакт в таблице.");
        return;
    }
    const QModelIndex source = proxy_->mapToSource(rows.first());
    const Contact& c = model_->contactAt(source.row());
    const int id = c.id;
    const QString name = QString::fromUtf8((c.lastName + " " + c.firstName).c_str());

    const auto answer = QMessageBox::question(
        this, "Удаление", QString("Удалить контакт «%1»?").arg(name));
    if (answer != QMessageBox::Yes) return;

    if (!book_.remove(id))
        QMessageBox::warning(this, "Удаление", "Контакт не найден.");
    refresh();
}
