// Тест модели и главного окна (без показа на экране: платформа "offscreen").
// Запуск: ./test_gui [снимок.png]  — со снимком окна, если указан файл.
#include <cstdio>
#include <iostream>
#include <QApplication>
#include <QSortFilterProxyModel>
#include <QTableView>
#include "../src/qt/ContactTableModel.h"
#include "../src/qt/MainWindow.h"
#include "../src/storage/FileStorage.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { std::cout << "FAIL: " #cond "\n"; ++fails; } } while (0)

static void add(PhoneBook& pb, const char* fn, const char* ln, const char* mail,
                const char* phone, const char* birth = "") {
    ContactForm f;
    f.firstName = fn; f.lastName = ln; f.email = mail; f.birthDate = birth;
    f.phones = {{PhoneType::Work, phone}};
    if (!pb.add(f).ok) { std::cout << "FAIL: add " << fn << "\n"; ++fails; }
}

// Фамилия в строке row (после сортировки/фильтра)
static QString lastName(MainWindow& w, int row) {
    return w.proxy()->index(row, ContactTableModel::LastName).data().toString();
}

int main(int argc, char** argv) {
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);

    std::remove("/tmp/test_gui.csv");
    FileStorage storage("/tmp/test_gui.csv");
    PhoneBook pb(storage);
    add(pb, "Иван",  "Петров",  "ivan@mail.ru",  "8(812)123-45-67", "20.05.1995");
    add(pb, "анна",  "Иванова", "anna@mail.ru",  "+79111111111",    "15.03.1990");
    add(pb, "Boris", "Zhukov",  "boris@x.fr",    "+7(911)2222222");

    MainWindow w(pb);
    w.resize(1150, 400);
    w.show();

    // Все контакты загружены; начальная сортировка — по фамилии
    CHECK(w.proxy()->rowCount() == 3);
    CHECK(lastName(w, 0) == "Zhukov");
    CHECK(lastName(w, 1) == "Иванова");
    CHECK(lastName(w, 2) == "Петров");

    // Сортировка по имени без учёта регистра: "анна" < "Boris"? (кириллица после латиницы)
    w.table()->sortByColumn(ContactTableModel::FirstName, Qt::AscendingOrder);
    CHECK(w.proxy()->index(0, ContactTableModel::FirstName).data().toString() == "Boris");
    CHECK(w.proxy()->index(1, ContactTableModel::FirstName).data().toString() == "анна");

    // Сортировка по дате рождения: без даты — первым
    w.table()->sortByColumn(ContactTableModel::BirthDate, Qt::AscendingOrder);
    CHECK(lastName(w, 0) == "Zhukov");
    CHECK(lastName(w, 1) == "Иванова");        // 1990
    CHECK(lastName(w, 2) == "Петров");         // 1995
    CHECK(w.proxy()->index(2, ContactTableModel::BirthDate).data().toString() == "20.05.1995");

    // Поиск по нескольким полям (И)
    w.setSearchText(Field::Email, "mail.ru");
    CHECK(w.proxy()->rowCount() == 2);
    w.setSearchText(Field::FirstName, "ИВАН");     // без учёта регистра
    CHECK(w.proxy()->rowCount() == 1);
    CHECK(lastName(w, 0) == "Петров");
    w.setSearchText(Field::Phone, "999");          // такого номера нет
    CHECK(w.proxy()->rowCount() == 0);

    // Сброс условий
    w.setSearchText(Field::Phone, "");
    w.setSearchText(Field::FirstName, "");
    w.setSearchText(Field::Email, "");
    CHECK(w.proxy()->rowCount() == 3);

    // Изменение в хранилище + refresh()
    add(pb, "Олег", "Смирнов", "oleg@mail.ru", "88120000000");
    w.refresh();
    CHECK(w.proxy()->rowCount() == 4);

    if (argc > 1) w.grab().save(argv[1]);

    std::cout << (fails ? "Des tests ont échoué\n" : "Tous les tests passent\n");
    return fails;
}
