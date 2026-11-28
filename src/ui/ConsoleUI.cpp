#include "ConsoleUI.h"
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {

const char* phoneTypeName(PhoneType t) {
    switch (t) {
        case PhoneType::Work:    return "рабочий";
        case PhoneType::Home:    return "домашний";
        case PhoneType::Service: return "служебный";
    }
    return "";
}

std::string dateToStr(const Date& d) {
    if (!d.isSet()) return "";
    std::ostringstream o;
    o << std::setfill('0') << std::setw(2) << d.day << '.'
      << std::setw(2) << d.month << '.' << d.year;
    return o.str();
}

// "да" : д, Д, y, Y
bool isYes(const std::string& s) {
    return s == "д" || s == "Д" || s == "y" || s == "Y";
}

const char* const kFieldNames[] = {"Имя", "Фамилия", "Отчество", "Адрес",
                                   "Дата рождения", "Email", "Телефон"};

} // namespace

// ---------------------------------------------------------------- ввод

// Печатает "подсказка [текущее значение] : ". Пустая строка = оставить текущее значение.
bool ConsoleUI::ask(const std::string& prompt, const std::string& current, std::string& out) {
    std::cout << prompt;
    if (!current.empty()) std::cout << " [" << current << "]";
    std::cout << " : " << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) { eof_ = true; return false; }
    out = line.empty() ? current : line;
    return true;
}

int ConsoleUI::askInt(const std::string& prompt) {
    std::string s;
    if (!ask(prompt, "", s)) return -1;
    try { return std::stoi(s); } catch (...) { return -1; }
}

int ConsoleUI::askField(const std::string& prompt) {
    for (int i = 0; i < 7; ++i) std::cout << "  " << i + 1 << ". " << kFieldNames[i] << '\n';
    int n = askInt(prompt);
    return (n >= 1 && n <= 7) ? n - 1 : -1;
}

void ConsoleUI::readPhones(ContactForm& form) {
    form.phones.clear();
    std::cout << "Номера (1 = рабочий, 2 = домашний, 3 = служебный). Пустая строка — закончить.\n";
    while (true) {
        std::string type;
        if (!ask("  Тип", "", type) || type.empty()) break;
        PhoneType t;
        if (type == "1") t = PhoneType::Work;
        else if (type == "2") t = PhoneType::Home;
        else if (type == "3") t = PhoneType::Service;
        else { std::cout << "  Неизвестный тип.\n"; continue; }
        std::string number;
        if (!ask("  Номер", "", number)) break;
        form.phones.push_back({t, number});
    }
}

// Заполняет форму. Уже имеющиеся значения предлагаются по умолчанию.
bool ConsoleUI::readForm(ContactForm& f) {
    return ask("Имя (обязательно)", f.firstName, f.firstName)
        && ask("Фамилия (обязательно)", f.lastName, f.lastName)
        && ask("Отчество", f.patronymic, f.patronymic)
        && ask("Адрес", f.address, f.address)
        && ask("Дата рождения ДД.ММ.ГГГГ", f.birthDate, f.birthDate)
        && ask("Email (обязательно)", f.email, f.email);
}

// ------------------------------------------------------------ вывод

void ConsoleUI::print(const Contact& c) const {
    std::cout << "[" << c.id << "] " << c.lastName << " " << c.firstName;
    if (!c.patronymic.empty()) std::cout << " " << c.patronymic;
    std::cout << "\n    Email : " << c.email << '\n';
    if (c.birthDate.isSet()) std::cout << "    Дата рождения : " << dateToStr(c.birthDate) << '\n';
    if (!c.address.empty())  std::cout << "    Адрес : " << c.address << '\n';
    std::cout << "    Телефоны :";
    for (const auto& p : c.phones) std::cout << "  " << phoneTypeName(p.type) << " " << p.number;
    std::cout << '\n';
}

void ConsoleUI::printAll(const std::vector<Contact>& list) const {
    if (list.empty()) { std::cout << "(контактов нет)\n"; return; }
    for (const auto& c : list) print(c);
    std::cout << "Всего контактов: " << list.size() << '\n';
}

// ------------------------------------------------------------- меню

void ConsoleUI::showList() {
    std::cout << "Сортировать по:\n";
    int f = askField("Поле (Enter = Фамилия)");
    if (eof_) return;
    if (f < 0) f = static_cast<int>(Field::LastName);
    std::string dir;
    ask("Порядок (1 = по возрастанию, 2 = по убыванию)", "1", dir);
    printAll(book_.sorted(static_cast<Field>(f), dir != "2"));
}

void ConsoleUI::addContact() {
    ContactForm form;
    while (!eof_) {
        if (!readForm(form)) return;
        if (form.phones.empty()) readPhones(form);
        if (eof_) return;
        Result r = book_.add(form);
        if (r.ok) { std::cout << "Контакт добавлен (id " << r.id << ").\n"; return; }
        std::cout << "Ошибки:\n";
        for (const auto& e : r.errors) std::cout << "  - " << e << '\n';
        std::string again;
        ask("Исправить? (д/н)", "д", again);
        if (!isYes(again)) return;
        // форма сохраняется: введённые значения предлагаются заново
        std::string phonesAgain;
        ask("Ввести номера заново? (д/н)", "н", phonesAgain);
        if (isYes(phonesAgain)) form.phones.clear();
    }
}

void ConsoleUI::editContact() {
    int id = askInt("Id контакта для изменения");
    if (eof_) return;

    const Contact* found = nullptr;
    auto all = book_.sorted(Field::LastName);
    for (const auto& c : all) if (c.id == id) { found = &c; break; }
    if (!found) { std::cout << "Контакт не найден.\n"; return; }

    ContactForm form;
    form.firstName = found->firstName;
    form.lastName = found->lastName;
    form.patronymic = found->patronymic;
    form.address = found->address;
    form.birthDate = dateToStr(found->birthDate);
    form.email = found->email;
    for (const auto& p : found->phones) form.phones.push_back({p.type, p.number});

    std::cout << "Пустая строка = оставить значение в скобках.\n";
    while (!eof_) {
        if (!readForm(form)) return;
        std::cout << "Текущие номера:";
        for (const auto& p : form.phones) std::cout << "  " << p.second;
        std::cout << '\n';
        std::string change;
        ask("Изменить номера? (д/н)", "н", change);
        if (isYes(change)) readPhones(form);
        if (eof_) return;

        Result r = book_.update(id, form);
        if (r.ok) { std::cout << "Контакт изменён.\n"; return; }
        std::cout << "Ошибки:\n";
        for (const auto& e : r.errors) std::cout << "  - " << e << '\n';
        std::string again;
        ask("Исправить? (д/н)", "д", again);
        if (!isYes(again)) return;
    }
}

void ConsoleUI::deleteContact() {
    int id = askInt("Id контакта для удаления");
    if (eof_) return;
    std::string sure;
    ask("Подтвердить удаление? (д/н)", "н", sure);
    if (!isYes(sure)) { std::cout << "Отменено.\n"; return; }
    std::cout << (book_.remove(id) ? "Контакт удалён.\n" : "Контакт не найден.\n");
}

void ConsoleUI::searchContacts() {
    std::cout << "Поиск: можно комбинировать несколько полей (И). Пустая строка — начать поиск.\n";
    std::vector<std::pair<Field, std::string>> criteria;
    while (!eof_) {
        int f = askField("Поле (Enter = начать поиск)");
        if (f < 0) break;
        std::string text;
        if (!ask(std::string("  ") + kFieldNames[f] + " содержит", "", text)) break;
        criteria.push_back({static_cast<Field>(f), text});
    }
    if (criteria.empty()) { std::cout << "Критерии не заданы.\n"; return; }
    printAll(book_.search(criteria));
}

void ConsoleUI::run() {
    while (!eof_) {
        std::cout << "\n=== Телефонный справочник ===\n"
                     "1. Показать (с сортировкой)\n2. Добавить\n3. Изменить\n"
                     "4. Удалить\n5. Поиск\n0. Выход\n";
        int choice = askInt("Выбор");
        if (eof_) break;
        switch (choice) {
            case 1: showList(); break;
            case 2: addContact(); break;
            case 3: editContact(); break;
            case 4: deleteContact(); break;
            case 5: searchContacts(); break;
            case 0: return;
            default: std::cout << "Неверный выбор.\n";
        }
    }
}
