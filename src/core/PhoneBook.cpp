#include "PhoneBook.h"
#include <algorithm>
#include <codecvt>
#include <iomanip>
#include <locale>
#include <sstream>
#include "../validation/Validator.h"

namespace {

// Minuscules pour ASCII + cyrillique (UTF-8), pour trier/chercher sans tenir compte de la casse.
std::string lower(const std::string& s) {
    std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
    std::wstring w;
    try { w = conv.from_bytes(s); } catch (...) { return s; }
    for (auto& c : w) {
        if (c >= L'A' && c <= L'Z') c += 32;
        else if (c >= 0x0410 && c <= 0x042F) c += 32;  // А-Я -> а-я
        else if (c == 0x0401) c = 0x0451;               // Ё -> ё
    }
    return conv.to_bytes(w);
}

std::string dateToStr(const Date& d) {
    if (!d.isSet()) return "";
    std::ostringstream o;
    o << std::setfill('0') << std::setw(2) << d.day << '.'
      << std::setw(2) << d.month << '.' << d.year;
    return o.str();
}

// Valeur textuelle d'un champ (pour la recherche)
std::string fieldText(const Contact& c, Field f) {
    switch (f) {
        case Field::FirstName:  return c.firstName;
        case Field::LastName:   return c.lastName;
        case Field::Patronymic: return c.patronymic;
        case Field::Address:    return c.address;
        case Field::BirthDate:  return dateToStr(c.birthDate);
        case Field::Email:      return c.email;
        case Field::Phone: {
            std::string all;
            for (const auto& p : c.phones) all += p.number + " ";
            return all;
        }
    }
    return "";
}

// Comparaison pour le tri : renvoie <0, 0, >0
int compare(const Contact& a, const Contact& b, Field f) {
    if (f == Field::BirthDate) {
        auto key = [](const Date& d) { return d.year * 10000 + d.month * 100 + d.day; };
        return key(a.birthDate) - key(b.birthDate);   // date absente (0) en premier
    }
    return lower(fieldText(a, f)).compare(lower(fieldText(b, f)));
}

bool contains(const std::string& text, const std::string& needle) {
    return lower(text).find(lower(needle)) != std::string::npos;
}

} // namespace

bool PhoneBook::validate(const ContactForm& f, Contact& out, std::vector<std::string>& errors) {
    out = Contact{};

    // --- champs obligatoires ---
    if (auto v = Validator::name(f.firstName)) out.firstName = *v;
    else errors.push_back("Имя неверное или пустое");

    if (auto v = Validator::name(f.lastName)) out.lastName = *v;
    else errors.push_back("Фамилия неверная или пустая");

    if (auto v = Validator::email(f.email)) out.email = *v;
    else errors.push_back("Email неверный или пустой");

    if (f.phones.empty()) {
        errors.push_back("Нужен хотя бы один номер телефона");
    }
    for (const auto& p : f.phones) {
        if (auto v = Validator::phone(p.second)) out.phones.push_back({p.first, *v});
        else errors.push_back("Неверный номер: " + p.second);
    }

    // --- champs facultatifs : validés seulement s'ils sont remplis ---
    if (!f.patronymic.empty() && f.patronymic.find_first_not_of(" \t") != std::string::npos) {
        if (auto v = Validator::name(f.patronymic)) out.patronymic = *v;
        else errors.push_back("Отчество неверное");
    }
    if (!f.birthDate.empty() && f.birthDate.find_first_not_of(" \t") != std::string::npos) {
        if (auto v = Validator::birthDate(f.birthDate)) out.birthDate = *v;
        else errors.push_back("Неверная дата рождения (формат ДД.ММ.ГГГГ, дата должна быть в прошлом)");
    }

    // Adresse : pas de règle imposée, on enlève juste les espaces inutiles
    size_t b = f.address.find_first_not_of(" \t\r\n");
    if (b != std::string::npos) {
        size_t e = f.address.find_last_not_of(" \t\r\n");
        out.address = f.address.substr(b, e - b + 1);
    }

    return errors.empty();
}

Result PhoneBook::add(const ContactForm& form) {
    Result r;
    Contact c;
    if (!validate(form, c, r.errors)) return r;
    r.id = storage_.add(c);
    r.ok = true;
    return r;
}

Result PhoneBook::update(int id, const ContactForm& form) {
    Result r;
    Contact c;
    if (!validate(form, c, r.errors)) return r;
    c.id = id;
    if (!storage_.update(c)) {
        r.errors.push_back("Контакт не найден");
        return r;
    }
    r.id = id;
    r.ok = true;
    return r;
}

bool PhoneBook::remove(int id) { return storage_.remove(id); }

std::vector<Contact> PhoneBook::sorted(Field field, bool ascending) {
    auto all = storage_.getAll();
    std::stable_sort(all.begin(), all.end(), [&](const Contact& a, const Contact& b) {
        int c = compare(a, b, field);
        return ascending ? c < 0 : c > 0;
    });
    return all;
}

std::vector<Contact> PhoneBook::search(
        const std::vector<std::pair<Field, std::string>>& criteria) {
    std::vector<Contact> result;
    for (const auto& c : storage_.getAll()) {
        bool ok = true;
        for (const auto& cr : criteria)
            if (!contains(fieldText(c, cr.first), cr.second)) { ok = false; break; }
        if (ok) result.push_back(c);
    }
    return result;
}

std::vector<Contact> PhoneBook::searchAny(const std::string& text) {
    static const Field all[] = {Field::FirstName, Field::LastName, Field::Patronymic,
                                Field::Address, Field::BirthDate, Field::Email, Field::Phone};
    std::vector<Contact> result;
    for (const auto& c : storage_.getAll()) {
        for (Field f : all)
            if (contains(fieldText(c, f), text)) { result.push_back(c); break; }
    }
    return result;
}
