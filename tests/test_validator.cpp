#include <iostream>
#include "../src/validation/Validator.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { std::cout << "FAIL: " #cond "\n"; ++fails; } } while (0)

int main() {
    // Noms
    CHECK(Validator::name("  Ivan  ").value() == "Ivan");
    CHECK(Validator::name("Анна-Мария").has_value());
    CHECK(Validator::name("Jean Paul 2").has_value());
    CHECK(!Validator::name("-Ivan").has_value());
    CHECK(!Validator::name("Ivan-").has_value());
    CHECK(!Validator::name("1Ivan").has_value());
    CHECK(!Validator::name("Iv@n").has_value());
    CHECK(!Validator::name("   ").has_value());

    // Téléphones (les 6 formats)
    for (auto p : {"+78121234567","88121234567","+7(812)1234567",
                   "8(812)1234567","+7(812)123-45-67","8(812)123-45-67"})
        CHECK(Validator::phone(p).value() == "+78121234567");
    CHECK(!Validator::phone("+7(812)123-4567").has_value());
    CHECK(!Validator::phone("7812123456").has_value());

    // Email
    CHECK(Validator::email(" user1 @ mail.ru ").value() == "user1@mail.ru");
    CHECK(!Validator::email("user@").has_value());
    CHECK(!Validator::email("us er@@mail.ru").has_value());

    // Dates
    CHECK(Validator::birthDate("29.02.2000").has_value());   // bissextile
    CHECK(!Validator::birthDate("29.02.1900").has_value());  // non bissextile
    CHECK(!Validator::birthDate("31.04.2000").has_value());
    CHECK(!Validator::birthDate("10.13.2000").has_value());
    CHECK(!Validator::birthDate("01.01.2999").has_value());  // futur

    std::cout << (fails ? "Des tests ont échoué\n" : "Tous les tests passent\n");
    return fails;
}
