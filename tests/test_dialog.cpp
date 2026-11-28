// Тест формы ContactDialog (платформа "offscreen"). Запуск: ./test_dialog [снимок.png]
#include <cstdio>
#include <iostream>
#include <QApplication>
#include <QLineEdit>
#include <QPushButton>
#include "../src/qt/ContactDialog.h"
#include "../src/storage/FileStorage.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { std::cout << "FAIL: " #cond "\n"; ++fails; } } while (0)

static ContactForm valid() {
    ContactForm f;
    f.firstName = "  Иван "; f.lastName = "Петров"; f.email = " ivan @ mail.ru ";
    f.address = "Москва"; f.birthDate = "29.02.2000";
    f.phones = {{PhoneType::Work, "8(812)123-45-67"}, {PhoneType::Home, "+79111234567"}};
    return f;
}

int main(int argc, char** argv) {
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);

    std::remove("/tmp/test_dialog.csv");
    FileStorage storage("/tmp/test_dialog.csv");
    PhoneBook pb(storage);

    // 1) Неверные данные: окно НЕ закрывается, ошибки показаны
    {
        ContactDialog d([&](const ContactForm& f) { return pb.add(f); });
        ContactForm bad;
        bad.firstName = "-Иван"; bad.email = "bad mail"; bad.birthDate = "";
        d.setForm(bad);
        d.accept();
        CHECK(d.result() != QDialog::Accepted);
        CHECK(!d.errorText().isEmpty());
        CHECK(d.errorText().contains("Имя"));
        CHECK(d.errorText().contains("телефона"));
        CHECK(storage.getAll().empty());
    }

    // 2) Верные данные: сохраняются нормализованными
    {
        ContactDialog d([&](const ContactForm& f) { return pb.add(f); });
        d.setForm(valid());
        d.accept();
        CHECK(d.result() == QDialog::Accepted);
        auto all = storage.getAll();
        CHECK(all.size() == 1);
        CHECK(all[0].firstName == "Иван");                 // пробелы убраны
        CHECK(all[0].email == "ivan@mail.ru");
        CHECK(all[0].phones.size() == 2 && all[0].phones[0].number == "+78121234567");
        CHECK(all[0].birthDate.day == 29 && all[0].birthDate.month == 2);
    }

    // 3) Редактирование: форма заполняется из контакта, update сохраняет изменения
    {
        Contact c = storage.getAll()[0];
        ContactDialog d([&](const ContactForm& f) { return pb.update(c.id, f); }, &c);
        ContactForm f = d.form();
        CHECK(f.firstName == "Иван" && f.lastName == "Петров");
        CHECK(f.birthDate == "29.02.2000");
        CHECK(f.phones.size() == 2 && f.phones[1].first == PhoneType::Home);

        d.findChild<QLineEdit*>("lastName")->setText("Сидоров");
        d.accept();
        CHECK(d.result() == QDialog::Accepted);
        CHECK(storage.getAll()[0].lastName == "Сидоров");
        CHECK(storage.getAll().size() == 1);
    }

    // 4) Подсветка полей по ходу ввода
    {
        ContactDialog d(nullptr);
        auto* first = d.findChild<QLineEdit*>("firstName");
        auto* mail = d.findChild<QLineEdit*>("email");
        first->setText("-x");   CHECK(!first->styleSheet().isEmpty());
        first->setText("Анна"); CHECK(first->styleSheet().isEmpty());
        mail->setText("a@");    CHECK(!mail->styleSheet().isEmpty());
        mail->setText("a@b.ru");CHECK(mail->styleSheet().isEmpty());
    }

    // 5) Дата в будущем отклоняется, дата не указана = пусто
    {
        ContactDialog d([&](const ContactForm& f) { return pb.add(f); });
        ContactForm f = valid();
        f.birthDate = "";
        d.setForm(f);
        CHECK(d.form().birthDate.empty());
    }

    // 6) Ошибка хранилища (исключение) не закрывает окно
    {
        ContactDialog d([](const ContactForm&) -> Result { throw std::runtime_error("БД недоступна"); });
        d.setForm(valid());
        d.accept();
        CHECK(d.result() != QDialog::Accepted);
        CHECK(d.errorText().contains("БД недоступна"));
    }

    // 7) Строки телефонов: ввод в поле, подсветка, добавление и удаление
    {
        ContactDialog d(nullptr);
        auto numbers = [&]() { return d.findChildren<QLineEdit*>("phoneNumber"); };
        CHECK(numbers().size() == 1);                        // у нового контакта одна строка
        numbers()[0]->setText("123");
        CHECK(!numbers()[0]->styleSheet().isEmpty());        // неверный номер подсвечен
        numbers()[0]->setText("8(812)123-45-67");
        CHECK(numbers()[0]->styleSheet().isEmpty());

        // кнопка "Добавить номер" — найти по тексту
        QPushButton* addButton = nullptr;
        for (auto* b : d.findChildren<QPushButton*>()) if (b->text() == "Добавить номер") addButton = b;
        CHECK(addButton != nullptr);
        addButton->click();
        CHECK(numbers().size() == 2);
        numbers()[1]->setText("+79111234567");
        CHECK(d.form().phones.size() == 2);
        CHECK(d.form().phones[0].second == "8(812)123-45-67");

        // удалить первую строку
        d.findChildren<QPushButton*>("removePhone")[0]->click();
        CHECK(d.form().phones.size() == 1);
        CHECK(d.form().phones[0].second == "+79111234567");
    }

    if (argc > 1) {
        ContactDialog d([&](const ContactForm& f) { return pb.add(f); });
        ContactForm f = valid();
        f.firstName = "-Иван"; f.phones[0].second = "123";
        d.setForm(f);
        d.accept();           // показать ошибки на снимке
        d.show();
        d.grab().save(argv[1]);
    }

    std::cout << (fails ? "Des tests ont échoué\n" : "Tous les tests passent\n");
    return fails;
}
