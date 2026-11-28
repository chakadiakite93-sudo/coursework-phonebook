// Test de PostgresStorage. Utilise la base "phonebook_test" (à créer, voir le guide)
// et la VIDE au démarrage : ne jamais pointer ce test vers ta vraie base.
#include <iostream>
#include <QCoreApplication>
#include "../src/qt/PostgresStorage.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { std::cout << "FAIL: " #cond "\n"; ++fails; } } while (0)

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);

    PgConfig cfg;
    cfg.database = "phonebook_test";

    try {
        {
            PostgresStorage s(cfg);
            for (const auto& c : s.getAll()) s.remove(c.id);   // base vide
            CHECK(s.getAll().empty());

            Contact a;
            a.firstName = "Иван"; a.lastName = "Петров";
            a.address = "ул. Ленина; д. 5 | кв: 12' \"2\"";    // caractères spéciaux
            a.birthDate = {29, 2, 2000};
            a.email = "ivan@mail.ru";
            a.phones = {{PhoneType::Work, "+78121234567"}, {PhoneType::Home, "+79111234567"}};
            int id1 = s.add(a);

            Contact b;
            b.firstName = "Anna"; b.lastName = "Durand"; b.email = "anna@x.fr";
            b.phones = {{PhoneType::Service, "+78120000000"}};
            int id2 = s.add(b);

            CHECK(id2 > id1);
            CHECK(s.getAll().size() == 2);
        }

        { // Nouvelle connexion : les données doivent être là (elles sont dans la base)
            PostgresStorage s(cfg);
            auto all = s.getAll();
            CHECK(all.size() == 2);
            CHECK(all[0].firstName == "Иван");
            CHECK(all[0].address == "ул. Ленина; д. 5 | кв: 12' \"2\"");
            CHECK(all[0].birthDate.day == 29 && all[0].birthDate.month == 2 && all[0].birthDate.year == 2000);
            CHECK(all[0].phones.size() == 2);
            CHECK(all[0].phones[1].type == PhoneType::Home);
            CHECK(!all[1].birthDate.isSet());                  // date NULL
            CHECK(all[1].phones.size() == 1 && all[1].phones[0].type == PhoneType::Service);

            // Modification : nom + remplacement des numéros + ajout d'une date
            Contact c = all[1];
            c.lastName = "Martin";
            c.birthDate = {1, 1, 1990};
            c.phones = {{PhoneType::Work, "+78125555555"}, {PhoneType::Home, "+78126666666"}};
            CHECK(s.update(c));
            Contact ghost; ghost.id = 999999; ghost.firstName = "X"; ghost.lastName = "X"; ghost.email = "x@x.fr";
            CHECK(!s.update(ghost));

            auto again = s.getAll();
            CHECK(again[1].lastName == "Martin");
            CHECK(again[1].birthDate.year == 1990);
            CHECK(again[1].phones.size() == 2 && again[1].phones[0].number == "+78125555555");

            // Suppression
            CHECK(s.remove(all[0].id));
            CHECK(!s.remove(all[0].id));
            CHECK(s.getAll().size() == 1);
        }
    } catch (const std::exception& e) {
        std::cout << "EXCEPTION: " << e.what() << "\n";
        return 2;
    }

    // Mauvais mot de passe : doit lever une exception claire
    try {
        PgConfig bad; bad.database = "phonebook_test"; bad.password = "mauvais";
        PostgresStorage s(bad);
        CHECK(false);
    } catch (const std::exception&) { /* attendu */ }

    std::cout << (fails ? "Des tests ont échoué\n" : "Tous les tests passent\n");
    return fails;
}
