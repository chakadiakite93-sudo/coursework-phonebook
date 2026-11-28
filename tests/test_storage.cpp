#include <cstdio>
#include <iostream>
#include "../src/storage/FileStorage.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { std::cout << "FAIL: " #cond "\n"; ++fails; } } while (0)

int main() {
    const std::string file = "/tmp/test_contacts.csv";
    std::remove(file.c_str());

    {
        FileStorage s(file);
        CHECK(s.getAll().empty());

        Contact a;
        a.firstName = "Иван"; a.lastName = "Петров";
        a.address = "ул. Ленина; д. 5 | кв: 12\\2";   // caractères spéciaux
        a.birthDate = {29, 2, 2000};
        a.email = "ivan@mail.ru";
        a.phones = {{PhoneType::Work, "+78121234567"}, {PhoneType::Home, "+79111234567"}};
        int id1 = s.add(a);

        Contact b;
        b.firstName = "Anna"; b.lastName = "Durand"; b.email = "anna@x.fr";
        b.phones = {{PhoneType::Service, "+78120000000"}};
        int id2 = s.add(b);

        CHECK(id1 == 1 && id2 == 2);
        CHECK(s.getAll().size() == 2);
    }

    { // Relecture depuis le fichier : tout doit être identique
        FileStorage s(file);
        auto all = s.getAll();
        CHECK(all.size() == 2);
        CHECK(all[0].firstName == "Иван");
        CHECK(all[0].address == "ул. Ленина; д. 5 | кв: 12\\2");
        CHECK(all[0].birthDate.day == 29 && all[0].birthDate.year == 2000);
        CHECK(all[0].phones.size() == 2);
        CHECK(all[0].phones[1].type == PhoneType::Home);
        CHECK(!all[1].birthDate.isSet());

        // Modification
        Contact c = all[1];
        c.lastName = "Martin";
        CHECK(s.update(c));
        CHECK(!s.update(Contact{99}));

        // Suppression
        CHECK(s.remove(1));
        CHECK(!s.remove(1));
    }

    { // Après relecture : 1 contact, et le prochain id ne réutilise pas 1 ou 2
        FileStorage s(file);
        auto all = s.getAll();
        CHECK(all.size() == 1 && all[0].lastName == "Martin");
        Contact n; n.firstName = "Z"; n.lastName = "Z"; n.email = "z@z.com";
        n.phones = {{PhoneType::Work, "+78120000001"}};
        CHECK(s.add(n) == 3);
    }

    std::cout << (fails ? "Des tests ont échoué\n" : "Tous les tests passent\n");
    return fails;
}
