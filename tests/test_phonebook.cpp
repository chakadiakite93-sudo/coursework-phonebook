#include <cstdio>
#include <iostream>
#include "../src/core/PhoneBook.h"
#include "../src/storage/FileStorage.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { std::cout << "FAIL: " #cond "\n"; ++fails; } } while (0)

static ContactForm make(const char* fn, const char* ln, const char* mail, const char* phone) {
    ContactForm f;
    f.firstName = fn; f.lastName = ln; f.email = mail;
    f.phones = {{PhoneType::Work, phone}};
    return f;
}

int main() {
    const std::string file = "/tmp/test_pb.csv";
    std::remove(file.c_str());
    FileStorage storage(file);
    PhoneBook pb(storage);

    // Ajout valide : espaces nettoyés, téléphone normalisé
    auto r1 = pb.add(make("  Ivan ", "Petrov", " ivan @ mail.ru ", "8(812)123-45-67"));
    CHECK(r1.ok && r1.id == 1);
    CHECK(pb.sorted(Field::FirstName)[0].firstName == "Ivan");
    CHECK(pb.sorted(Field::FirstName)[0].email == "ivan@mail.ru");
    CHECK(pb.sorted(Field::FirstName)[0].phones[0].number == "+78121234567");

    // Champs obligatoires / invalides
    ContactForm bad;
    auto rb = pb.add(bad);
    CHECK(!rb.ok && rb.errors.size() == 4);  // prénom, nom, email, téléphone
    CHECK(!pb.add(make("-Ivan", "X", "a@b.c", "88121234567")).ok);
    CHECK(!pb.add(make("Ivan", "X", "a@b.c", "123")).ok);
    ContactForm badDate = make("Ivan", "X", "a@b.c", "88121234567");
    badDate.birthDate = "31.04.2000";
    CHECK(!pb.add(badDate).ok);
    CHECK(pb.sorted(Field::FirstName).size() == 1);  // rien d'ajouté par les échecs

    // Plus de contacts
    ContactForm a = make("Анна", "Иванова", "anna@mail.ru", "+79111111111");
    a.birthDate = "15.03.1990"; a.address = "Москва";
    CHECK(pb.add(a).ok);
    ContactForm b = make("boris", "Zhukov", "boris@x.fr", "+7(911)2222222");
    b.birthDate = "01.01.1985";
    CHECK(pb.add(b).ok);

    // Tri (insensible à la casse)
    auto byFirst = pb.sorted(Field::FirstName);
    CHECK(byFirst[0].firstName == "boris");   // b < i (ASCII) avant Cyrillique
    CHECK(byFirst[1].firstName == "Ivan");
    auto desc = pb.sorted(Field::FirstName, false);
    CHECK(desc[0].firstName == "Анна");
    auto byBirth = pb.sorted(Field::BirthDate);
    CHECK(!byBirth[0].birthDate.isSet());      // Ivan sans date en premier
    CHECK(byBirth[1].birthDate.year == 1985);

    // Recherche sur plusieurs champs (ET)
    CHECK(pb.search({{Field::LastName, "pet"}}).size() == 1);
    CHECK(pb.search({{Field::Email, "mail.ru"}}).size() == 2);
    CHECK(pb.search({{Field::Email, "mail.ru"}, {Field::FirstName, "ивАН"}}).size() == 0);
    CHECK(pb.search({{Field::Email, "mail.ru"}, {Field::FirstName, "АННА"}}).size() == 1);
    CHECK(pb.search({{Field::Phone, "+7911"}}).size() == 2);

    // Recherche simple (OU sur tous les champs)
    CHECK(pb.searchAny("москва").size() == 1);
    CHECK(pb.searchAny("zhukov").size() == 1);

    // Modification
    ContactForm upd = make("Ivan", "Sidorov", "ivan@mail.ru", "88121234567");
    CHECK(pb.update(1, upd).ok);
    CHECK(pb.search({{Field::LastName, "sidorov"}}).size() == 1);
    CHECK(!pb.update(1, bad).ok);
    CHECK(!pb.update(99, upd).ok);

    // Suppression
    CHECK(pb.remove(1));
    CHECK(!pb.remove(1));
    CHECK(pb.sorted(Field::FirstName).size() == 2);

    std::cout << (fails ? "Des tests ont échoué\n" : "Tous les tests passent\n");
    return fails;
}
